// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "core/capture.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusUnixFileDescriptor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QPainter>
#include <QPixmap>
#include <QRandomGenerator>
#include <QScreen>
#include <QSocketNotifier>
#include <QStandardPaths>
#include <QUrl>

#include <cerrno>
#include <fcntl.h>
#include <unistd.h>

namespace {
const QString kKWinService = QStringLiteral("org.kde.KWin");
const QString kKWinPath = QStringLiteral("/org/kde/KWin/ScreenShot2");
const QString kKWinIface = QStringLiteral("org.kde.KWin.ScreenShot2");
const QString kPortalService = QStringLiteral("org.freedesktop.portal.Desktop");
const QString kPortalPath = QStringLiteral("/org/freedesktop/portal/desktop");
constexpr int kTimeoutMs = 8000;
}   // namespace

ScreenCapture::ScreenCapture(QObject *parent)
    : QObject(parent)
{
    m_timeout.setSingleShot(true);
    m_timeout.setInterval(kTimeoutMs);
    connect(&m_timeout, &QTimer::timeout, this, [this] {
        fallback(QStringLiteral("%1: sem resposta em %2 s").arg(m_stage).arg(kTimeoutMs / 1000));
    });
}

ScreenCapture::~ScreenCapture()
{
    closePipe();
}

QRect ScreenCapture::workspaceGeometry()
{
    QRect r;
    for (QScreen *s : QGuiApplication::screens())
        r = r.united(s->geometry());
    return r;
}

void ScreenCapture::start()
{
    const QString file = qEnvironmentVariable("PSHOT_CAPTURE_FILE");
    if (!file.isEmpty()) {
        if (!tryFile(file))
            emit failed(QStringLiteral("Não foi possível abrir %1").arg(file));
        return;
    }
    if (QGuiApplication::platformName() == QLatin1String("xcb")) {
        if (tryX11())
            return;
    }
    m_stage = QStringLiteral("kwin");
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.isConnected() && bus.interface()->isServiceRegistered(kKWinService))
        tryKWin(QStringLiteral("CaptureWorkspace"));
    else
        fallback(QStringLiteral("KWin não encontrado no D-Bus"));
}

// ---------- 1. KWin ScreenShot2 ----------------------------------------------------------------

void ScreenCapture::tryKWin(const QString &method)
{
    closePipe();
    m_data.clear();
    m_meta.clear();
    m_gotMeta = m_eof = m_done = false;
    m_stage = QStringLiteral("kwin");

    int fds[2];
    if (::pipe2(fds, O_CLOEXEC) != 0) {
        fallback(QStringLiteral("kwin: pipe falhou"));
        return;
    }
    ::fcntl(fds[0], F_SETFL, ::fcntl(fds[0], F_GETFL) | O_NONBLOCK);
    m_fd = fds[0];
    m_notifier = new QSocketNotifier(m_fd, QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &ScreenCapture::readPipe);

    QVariantMap options;
    options.insert(QStringLiteral("native-resolution"), true);   // pixels reais em HiDPI
    options.insert(QStringLiteral("include-cursor"), false);

    QDBusPendingCall call = [&] {
        QDBusMessage msg = QDBusMessage::createMethodCall(kKWinService, kKWinPath, kKWinIface, method);
        if (method == QLatin1String("CaptureArea")) {
            const QRect ws = workspaceGeometry();
            msg << ws.x() << ws.y() << uint(ws.width()) << uint(ws.height());
        }
        // O QDBusUnixFileDescriptor duplica a ponta de escrita; a mensagem leva a cópia
        msg << options << QVariant::fromValue(QDBusUnixFileDescriptor(fds[1]));
        return QDBusConnection::sessionBus().asyncCall(msg, kTimeoutMs);
    }();
    ::close(fds[1]);   // só o KWin escreve; assim o fim dos dados vira EOF

    auto *watcher = new QDBusPendingCallWatcher(call, this);
    watcher->setProperty("method", method);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, &ScreenCapture::kwinReplied);
    m_timeout.start();
}

void ScreenCapture::kwinReplied(QDBusPendingCallWatcher *watcher)
{
    watcher->deleteLater();
    if (m_done || m_stage != QLatin1String("kwin"))
        return;
    QDBusPendingReply<QVariantMap> reply = *watcher;
    if (reply.isError()) {
        const QDBusError err = reply.error();
        // KWin antigo sem CaptureWorkspace: pede a área de todos os monitores
        if (err.type() == QDBusError::UnknownMethod
            && watcher->property("method").toString() == QLatin1String("CaptureWorkspace")) {
            tryKWin(QStringLiteral("CaptureArea"));
            return;
        }
        fallback(QStringLiteral("kwin: %1 (%2)").arg(err.name(), err.message()));
        return;
    }
    m_meta = reply.value();
    m_gotMeta = true;
    kwinMaybeDone();
}

void ScreenCapture::readPipe()
{
    char buf[65536];
    for (;;) {
        const ssize_t n = ::read(m_fd, buf, sizeof buf);
        if (n > 0) {
            m_data.append(buf, n);
            continue;
        }
        if (n == 0)
            m_eof = true;
        else if (errno == EINTR)
            continue;
        else if (errno != EAGAIN && errno != EWOULDBLOCK)
            m_eof = true;
        break;
    }
    if (m_eof && m_notifier)
        m_notifier->setEnabled(false);
    kwinMaybeDone();
}

void ScreenCapture::kwinMaybeDone()
{
    if (m_done || !m_gotMeta)
        return;
    const qint64 expected = m_meta.value(QStringLiteral("stride")).toLongLong()
                            * m_meta.value(QStringLiteral("height")).toLongLong();
    // Termina no EOF ou quando todos os bytes chegaram (o que vier primeiro)
    if (!m_eof && (expected <= 0 || m_data.size() < expected))
        return;
    QString err;
    const QImage img = imageFromRaw(m_data, m_meta, &err);
    m_data.clear();
    closePipe();
    if (img.isNull()) {
        fallback(QStringLiteral("kwin: %1").arg(err));
        return;
    }
    deliver(img, QStringLiteral("kwin"));
}

QImage ScreenCapture::imageFromRaw(const QByteArray &data, const QVariantMap &meta, QString *error)
{
    auto fail = [error](const QString &m) {
        if (error)
            *error = m;
        return QImage();
    };
    const QString type = meta.value(QStringLiteral("type"), QStringLiteral("raw")).toString();
    if (type != QLatin1String("raw"))
        return fail(QStringLiteral("tipo de dados desconhecido: %1").arg(type));
    const int w = meta.value(QStringLiteral("width")).toInt();
    const int h = meta.value(QStringLiteral("height")).toInt();
    const int stride = meta.value(QStringLiteral("stride")).toInt();
    const int fmt = meta.value(QStringLiteral("format")).toInt();
    if (w <= 0 || h <= 0 || fmt <= QImage::Format_Invalid || fmt >= QImage::NImageFormats)
        return fail(QStringLiteral("metadados inválidos"));
    QImage img(w, h, QImage::Format(fmt));
    if (img.isNull())
        return fail(QStringLiteral("sem memória para %1×%2").arg(w).arg(h));
    const int rowBytes = qMin<int>(img.bytesPerLine(), stride);
    if (stride < (w * img.depth() + 7) / 8 || data.size() < qint64(stride) * h)
        return fail(QStringLiteral("dados incompletos (%1 de %2 bytes)").arg(data.size()).arg(qint64(stride) * h));
    for (int y = 0; y < h; ++y)
        memcpy(img.scanLine(y), data.constData() + qint64(y) * stride, rowBytes);
    return img;
}

void ScreenCapture::closePipe()
{
    if (m_notifier) {
        m_notifier->setEnabled(false);
        m_notifier->deleteLater();
        m_notifier = nullptr;
    }
    if (m_fd >= 0) {
        ::close(m_fd);
        m_fd = -1;
    }
}

// ---------- 2. Portal XDG ----------------------------------------------------------------------

void ScreenCapture::tryPortal()
{
    m_stage = QStringLiteral("portal");
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected() || !bus.interface()->isServiceRegistered(kPortalService)) {
        fallback(QStringLiteral("portal XDG não encontrado"));
        return;
    }
    const QString token = QStringLiteral("pshot%1").arg(QRandomGenerator::global()->generate());
    QString sender = bus.baseService().mid(1);
    sender.replace(QLatin1Char('.'), QLatin1Char('_'));
    m_portalHandle = QStringLiteral("/org/freedesktop/portal/desktop/request/%1/%2").arg(sender, token);
    bus.connect(kPortalService, m_portalHandle, QStringLiteral("org.freedesktop.portal.Request"),
                QStringLiteral("Response"), this, SLOT(portalResponse(uint, QVariantMap)));

    QVariantMap options;
    options.insert(QStringLiteral("handle_token"), token);
    options.insert(QStringLiteral("interactive"), false);
    options.insert(QStringLiteral("modal"), false);
    QDBusMessage msg = QDBusMessage::createMethodCall(kPortalService, kPortalPath,
        QStringLiteral("org.freedesktop.portal.Screenshot"), QStringLiteral("Screenshot"));
    msg << QString() << options;
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(msg), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        if (w->isError() && !m_done && m_stage == QLatin1String("portal"))
            fallback(QStringLiteral("portal: %1").arg(w->error().message()));
    });
    // O portal pode mostrar um pedido de permissão ao usuário: espera mais
    m_timeout.start(60000);
}

void ScreenCapture::portalResponse(uint response, const QVariantMap &results)
{
    if (m_done || m_stage != QLatin1String("portal"))
        return;
    QDBusConnection::sessionBus().disconnect(kPortalService, m_portalHandle,
        QStringLiteral("org.freedesktop.portal.Request"), QStringLiteral("Response"),
        this, SLOT(portalResponse(uint, QVariantMap)));
    if (response != 0) {
        fallback(response == 1 ? QStringLiteral("portal: captura recusada pelo usuário")
                               : QStringLiteral("portal: falha (%1)").arg(response));
        return;
    }
    const QString path = QUrl(results.value(QStringLiteral("uri")).toString()).toLocalFile();
    QImage img(path);
    // O portal entrega a captura como arquivo. Se ele ficou numa pasta temporária, some com ele:
    // o PShot não guarda capturas sem o usuário pedir.
    const QString dir = QFileInfo(path).absolutePath();
    const QString runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (!path.isEmpty() && (dir.startsWith(QDir::tempPath()) || (!runtime.isEmpty() && dir.startsWith(runtime))))
        QFile::remove(path);
    portalDone(img);
}

void ScreenCapture::portalDone(const QImage &img)
{
    if (img.isNull()) {
        fallback(QStringLiteral("portal: imagem vazia"));
        return;
    }
    deliver(img, QStringLiteral("portal"));
}

// ---------- 3. X11 e arquivo -------------------------------------------------------------------

bool ScreenCapture::tryX11()
{
    const QRect ws = workspaceGeometry();
    qreal scale = 1.0;
    for (QScreen *s : QGuiApplication::screens())
        scale = qMax(scale, s->devicePixelRatio());
    QImage img(ws.size() * scale, QImage::Format_RGB32);
    if (img.isNull())
        return false;
    img.fill(Qt::black);
    QPainter p(&img);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    bool any = false;
    for (QScreen *s : QGuiApplication::screens()) {
        const QPixmap pm = s->grabWindow(0);
        if (pm.isNull())
            continue;
        const QRect g = s->geometry();
        p.drawPixmap(QRectF(QPointF(g.topLeft() - ws.topLeft()) * scale, QSizeF(g.size()) * scale),
                     pm, QRectF(QPointF(0, 0), QSizeF(pm.size())));
        any = true;
    }
    p.end();
    if (!any)
        return false;
    deliver(img, QStringLiteral("x11"));
    return true;
}

bool ScreenCapture::tryFile(const QString &path)
{
    QImage img(path);
    if (img.isNull())
        return false;
    deliver(img, QStringLiteral("file"));
    return true;
}

// ---------- Resultado --------------------------------------------------------------------------

void ScreenCapture::deliver(const QImage &img, const QString &backend)
{
    if (m_done)
        return;
    m_done = true;
    m_timeout.stop();
    CapturedFrame f;
    f.image = CapturedFrame::normalized(img);
    f.image.setDevicePixelRatio(1.0);
    f.workspace = workspaceGeometry();
    f.scale = CapturedFrame::scaleFor(f.image.size(), f.workspace);
    f.backend = backend;
    emit finished(f);
}

void ScreenCapture::fallback(const QString &why)
{
    if (m_done)
        return;
    m_errors << why;
    m_timeout.stop();
    if (m_stage == QLatin1String("kwin")) {
        closePipe();
        tryPortal();
        return;
    }
    m_done = true;
    closePipe();
    emit failed(m_errors.join(QStringLiteral("; ")));
}
