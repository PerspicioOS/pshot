// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "app/session.h"

#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QJSEngine>
#include <QQmlEngine>
#include <QTimer>

#include "core/clipboardkeeper.h"
#include "core/exporter.h"
#include "core/settings.h"

namespace {
Session *g_instance = nullptr;

// Espessuras em unidades lógicas (fino, médio, grosso); multiplicadas pela escala da captura
constexpr qreal kStroke[3] = {2, 4, 8};
constexpr qreal kHighlight[3] = {12, 18, 28};
constexpr qreal kBlock[3] = {8, 14, 22};
constexpr qreal kFont[3] = {16, 24, 36};
}   // namespace

Session::Session(Settings *settings, ClipboardKeeper *clipboard, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_clipboard(clipboard)
{
    if (!g_instance)
        g_instance = this;
    if (m_settings) {
        m_color = m_settings->color();
        m_thickness = m_settings->thickness();
    } else {
        m_color = QColor(0xE5, 0x48, 0x4D);
    }
}

Session::~Session()
{
    if (g_instance == this)
        g_instance = nullptr;
}

Session *Session::instance()
{
    return g_instance;
}

Session *Session::create(QQmlEngine *, QJSEngine *)
{
    QJSEngine::setObjectOwnership(g_instance, QJSEngine::CppOwnership);
    return g_instance;
}

void Session::setFrame(const CapturedFrame &frame)
{
    m_frame = frame;
    m_doc.reset(frame.image);
    m_selection = QRectF(frame.image.rect());   // começa com tudo selecionado
    m_mode = QStringLiteral("select");
    m_finished = false;
    emit readyChanged();
    emit selectionChanged();
    emit modeChanged();
    bump();
}

void Session::release()
{
    m_doc.clear();
    m_frame.image = QImage();
}

void Session::bump()
{
    ++m_revision;
    emit revisionChanged();
}

// ---------- Seleção ----------------------------------------------------------------------------

void Session::setSelection(const QRectF &r)
{
    if (!ready())
        return;
    QRectF n = r.normalized().intersected(QRectF(m_frame.image.rect()));
    if (n.width() < 1)
        n.setWidth(1);
    if (n.height() < 1)
        n.setHeight(1);
    if (n == m_selection)
        return;
    m_selection = n;
    emit selectionChanged();
}

bool Session::fullSelection() const
{
    return ready() && selectionPixels() == m_frame.image.rect();
}

QRect Session::selectionPixels() const
{
    // Arredonda as bordas (não o tamanho), para a área exportada bater com a moldura vista
    const int l = qRound(m_selection.left());
    const int t = qRound(m_selection.top());
    const int r = qRound(m_selection.right());
    const int b = qRound(m_selection.bottom());
    return QRect(QPoint(l, t), QPoint(r - 1, b - 1)).intersected(m_frame.image.rect());
}

void Session::selectAll()
{
    setSelection(QRectF(m_frame.image.rect()));
}

// ---------- Edição -----------------------------------------------------------------------------

void Session::beginEdit()
{
    if (m_mode == QLatin1String("edit"))
        return;
    m_mode = QStringLiteral("edit");
    emit modeChanged();
}

void Session::endEdit()
{
    if (m_mode == QLatin1String("select"))
        return;
    m_mode = QStringLiteral("select");
    emit modeChanged();
}

void Session::setTool(const QString &t)
{
    if (t == m_tool)
        return;
    m_tool = t;
    emit toolChanged();
}

void Session::setColor(const QColor &c)
{
    if (!c.isValid() || c == m_color)
        return;
    m_color = c;
    if (m_settings)
        m_settings->setColor(c);
    emit styleChanged();
}

void Session::setThickness(int level)
{
    level = qBound(0, level, 2);
    if (level == m_thickness)
        return;
    m_thickness = level;
    if (m_settings)
        m_settings->setThickness(level);
    emit styleChanged();
}

qreal Session::sizeFor(const QString &tool) const
{
    const qreal s = ready() ? m_frame.scale : 1.0;
    if (tool == QLatin1String("highlight"))
        return kHighlight[m_thickness] * s;
    if (tool == QLatin1String("pixelate"))
        return kBlock[m_thickness] * s;
    if (tool == QLatin1String("text"))
        return kFont[m_thickness] * s;
    return kStroke[m_thickness] * s;
}

bool Session::addShape(const QString &tool, const QVariantList &points)
{
    bool ok = false;
    Annotation a;
    a.kind = Annotation::kindFromName(tool, &ok);
    if (!ok || a.kind == Annotation::Text || !ready())
        return false;
    for (const QVariant &v : points)
        a.points.append(v.toPointF());
    a.color = m_color;
    a.width = sizeFor(tool);
    if (!m_doc.add(a))
        return false;
    bump();
    return true;
}

bool Session::addText(qreal x, qreal y, const QString &text)
{
    if (!ready())
        return false;
    Annotation a;
    a.kind = Annotation::Text;
    a.points = {QPointF(x, y)};
    a.text = text;
    a.color = m_color;
    a.fontPx = sizeFor(QStringLiteral("text"));
    if (!m_doc.add(a))
        return false;
    bump();
    return true;
}

void Session::undo()
{
    if (m_doc.undo())
        bump();
}

void Session::redo()
{
    if (m_doc.redo())
        bump();
}

// ---------- Exportação -------------------------------------------------------------------------

bool Session::webpAvailable() const
{
    return Exporter::isAvailable(QStringLiteral("webp"));
}

QImage Session::exportImage() const
{
    return m_doc.exportRegion(selectionPixels());
}

bool Session::copy()
{
    if (m_finished || !ready())
        return false;
    const QImage img = exportImage();
    if (img.isNull() || !m_clipboard || !m_clipboard->copy(img)) {
        emit errorOccurred(QStringLiteral("Não foi possível copiar a captura."));
        return false;
    }
    m_finished = true;
    emit finished(true);
    return true;
}

bool Session::saveTo(const QString &path, const QString &format, QString *error)
{
    const int quality = m_settings ? m_settings->quality() : 92;
    return Exporter::write(exportImage(), path, format, quality, error);
}

bool Session::save()
{
    if (m_finished || !ready())
        return false;
    const QString dir = m_settings ? m_settings->saveDirectory() : Settings::defaultSaveDirectory();
    const QString format = m_settings ? m_settings->format() : QStringLiteral("png");
    // Salvar é sempre um pedido do usuário; a pasta é criada só neste momento
    if (!QDir().mkpath(dir)) {
        emit errorOccurred(QStringLiteral("Não foi possível criar a pasta %1.").arg(dir));
        return false;
    }
    QString error;
    const QString path = Exporter::uniqueFileName(dir, format, QDateTime::currentDateTime());
    if (!saveTo(path, format, &error)) {
        emit errorOccurred(error);
        return false;
    }
    m_finished = true;
    emit finished(false);
    return true;
}

void Session::saveAs()
{
    if (m_finished || !ready())
        return;
    // A sobreposição ocupa a tela toda e fica por cima: some enquanto o diálogo do sistema
    // está aberto. A captura continua congelada na memória.
    emit hideRequested();
    QTimer::singleShot(0, this, [this] {
        const QString start = m_settings ? m_settings->lastDialogDirectory() : QDir::homePath();
        const QString fmt = m_settings ? m_settings->format() : QStringLiteral("png");
        const QStringList filters = Exporter::dialogFilters();
        QString selected;
        for (const QString &f : filters)
            if (Exporter::formatForFilter(f) == fmt)
                selected = f;
        QString path = QFileDialog::getSaveFileName(nullptr, QStringLiteral("Salvar captura como"),
            Exporter::uniqueFileName(start, fmt, QDateTime::currentDateTime()),
            filters.join(QStringLiteral(";;")), &selected);
        if (path.isEmpty()) {
            emit showRequested();
            return;
        }
        QString format = Exporter::formatForPath(path);
        if (format.isEmpty()) {
            format = Exporter::formatForFilter(selected);
            path += QLatin1Char('.') + Exporter::extensionFor(format);
        }
        QString error;
        if (!saveTo(path, format, &error)) {
            emit showRequested();
            emit errorOccurred(error);
            return;
        }
        if (m_settings)
            m_settings->setLastDialogDirectory(QFileInfo(path).absolutePath());
        m_finished = true;
        emit finished(false);
    });
}

void Session::cancel()
{
    if (m_finished)
        return;
    m_finished = true;
    emit finished(false);
}
