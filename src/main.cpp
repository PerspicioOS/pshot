// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include <QApplication>
#include <QCommandLineParser>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QIcon>
#include <QLockFile>
#include <QMessageBox>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTextStream>
#include <QTimer>

#include <memory>

#include <malloc.h>

#include "app/session.h"
#include "core/capture.h"
#include "core/clipboardholder.h"
#include "core/clipboardkeeper.h"
#include "core/settings.h"
#include "ui/iconprovider.h"
#include "ui/shotimageprovider.h"

namespace {

// Memória do processo (RSS e pico), em KB, lida de /proc. Só para a medição de desempenho.
QString memoryReport()
{
    QString rss, hwm;
    QFile status(QStringLiteral("/proc/self/status"));
    if (status.open(QIODevice::ReadOnly)) {
        for (const QByteArray &line : status.readAll().split('\n')) {
            if (line.startsWith("VmRSS:"))
                rss = QString::fromLatin1(line.mid(6).trimmed().split(' ').value(0));
            else if (line.startsWith("VmHWM:"))
                hwm = QString::fromLatin1(line.mid(6).trimmed().split(' ').value(0));
        }
    }
    return QStringLiteral("RSS %1 HWM %2").arg(rss, hwm);
}

QString lockPath()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (dir.isEmpty())
        dir = QDir::tempPath();
    return QDir(dir).filePath(QStringLiteral("pshot.lock"));
}

// ---------- Guarda da área de transferência num processo mínimo ----------
//
// Quem copia é quem entrega os dados quando outro programa cola, então alguém precisa continuar
// rodando. Em vez do processo da interface (que já carregou QML e o driver gráfico), um
// processo novo e mínimo do próprio pshot ("--hold-clipboard": só QtGui, sem janelas) recebe o
// PNG pela memória (memfd, nada vai para o disco), assume a área de transferência e a interface
// encerra de vez. No máximo um processo desses fica rodando (ver core/clipboardholder.h).

bool helperSupported()
{
    if (qEnvironmentVariableIsSet("PSHOT_NO_CLIPBOARD_HELPER"))
        return false;
#ifdef HAVE_KGUIADDONS
    return true;    // KSystemClipboard funciona sem janela nem foco (Wayland e X11)
#else
    return QGuiApplication::platformName() == QLatin1String("xcb");   // no Wayland o Qt exige foco
#endif
}

int holdClipboard(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("PShot"));
    app.setOrganizationName(QStringLiteral("Perspicio"));
    QGuiApplication::setDesktopFileName(QStringLiteral("pshot"));
    app.setQuitOnLastWindowClosed(false);

    QByteArray png = ClipboardHolder::readPng();
    ClipboardKeeper keeper;
    const bool ok = keeper.copyPng(png);
    png.clear();
    png.squeeze();
    if (!ok) {
        ClipboardHolder::reportStatus(false);
        return 1;
    }
    // Só agora, com a imagem já assumida, encerra o processo de retenção anterior e toma a vaga
    // única (BUG-001); a área de transferência não fica vazia em nenhum momento. O "pronto" vai
    // para a interface depois disso: quando ela fecha, já existe um único processo de retenção.
    std::unique_ptr<QLockFile> slot(ClipboardHolder::claimSlot());
    ClipboardHolder::reportStatus(true);
    keeper.keepAlive();
    QObject::connect(&keeper, &ClipboardKeeper::released, &app, &QCoreApplication::quit);
    if (qEnvironmentVariableIsSet("PSHOT_REPORT_MEMORY"))
        QTimer::singleShot(500, &app, [] { QTextStream(stdout) << "MEMORIA_AUXILIAR " << memoryReport() << Qt::endl; });
    return app.exec();
}

}   // namespace

int main(int argc, char *argv[])
{
    QElapsedTimer startup;
    startup.start();

    // Processo auxiliar que só guarda a área de transferência (ver holdClipboard)
    if (argc == 2 && qstrcmp(argv[1], "--hold-clipboard") == 0)
        return holdClipboard(argc, argv);

    // 1) Linha de comando sem interface: "pshot --help" e "--version" funcionam sem tela
    {
        QCoreApplication core(argc, argv);
        core.setApplicationName(QStringLiteral("pshot"));
        core.setApplicationVersion(QStringLiteral(PSHOT_VERSION));
        QCommandLineParser parser;
        parser.setApplicationDescription(QStringLiteral(
            "PShot - Perspicio Screenshot: captura e edição rápida de tela\n\n"
            "Sem opções, captura a tela inteira e abre a seleção interativa.\n"
            "Atalhos: Ctrl+C copiar, Ctrl+S salvar, Ctrl+Shift+S salvar como,\n"
            "Ctrl+Z desfazer, Ctrl+Shift+Z refazer, Esc cancelar."));
        const QCommandLineOption help = parser.addHelpOption();
        const QCommandLineOption version = parser.addVersionOption();
        if (!parser.parse(core.arguments())) {
            QTextStream(stderr) << "pshot: " << parser.errorText() << "\nUse pshot --help para ver as opções.\n";
            return 2;
        }
        if (parser.isSet(help))
            parser.showHelp(0);
        if (parser.isSet(version))
            parser.showVersion();
    }

    // 2) Interface. QApplication só por causa do diálogo "Salvar como" nativo do sistema.
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("PShot"));
    app.setOrganizationName(QStringLiteral("Perspicio"));
    app.setApplicationDisplayName(QStringLiteral("PShot"));
    app.setApplicationVersion(QStringLiteral(PSHOT_VERSION));
    QGuiApplication::setDesktopFileName(QStringLiteral("pshot"));
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral("pshot"), QIcon(QStringLiteral(":/pshot/pshot.svg"))));
    // As janelas somem durante o "Salvar como"; o fim é decidido pela Session, não pelo Qt
    app.setQuitOnLastWindowClosed(false);
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    // Uma captura por vez: Print Screen apertado de novo com a seleção aberta não abre outra
    QLockFile lock(lockPath());
    lock.setStaleLockTime(0);
    if (!lock.tryLock(0)) {
        QTextStream(stderr) << "pshot: já existe uma captura aberta.\n";
        return 0;
    }

    Settings settings;
    ClipboardKeeper clipboard;
    Session session(&settings, &clipboard);
    ScreenCapture capture;
    QQmlApplicationEngine *engine = nullptr;
    std::unique_ptr<QLockFile> holderSlot;
    const QByteArray probe = qgetenv("PSHOT_BENCH_PROBE");

    QObject::connect(&capture, &ScreenCapture::failed, &app, [&](const QString &reason) {
        QTextStream(stderr) << "pshot: não foi possível capturar a tela: " << reason << "\n";
        if (!probe.isEmpty()) {
            QCoreApplication::exit(1);
            return;
        }
        QMessageBox::critical(nullptr, QStringLiteral("PShot"),
            QStringLiteral("Não foi possível capturar a tela.\n\n"
                           "No KDE Plasma (Wayland), o PShot precisa estar instalado pelo pacote "
                           "(/usr/bin/pshot) para o KWin autorizar a captura, ou o portal XDG "
                           "(xdg-desktop-portal-kde) precisa estar disponível.\n\nDetalhes: %1").arg(reason));
        QCoreApplication::exit(1);
    });

    QObject::connect(&capture, &ScreenCapture::finished, &app, [&](const CapturedFrame &frame) {
        const qint64 capturedAt = startup.elapsed();
        session.setFrame(frame);
        engine = new QQmlApplicationEngine;
        engine->addImageProvider(QStringLiteral("shot"), new ShotImageProvider);
        engine->addImageProvider(QStringLiteral("pshot"), new IconProvider);
        QObject::connect(engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                         [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
        engine->loadFromModule("PShot", "Main");

        // Medição (docs/RELATORIO.md): PSHOT_BENCH_PROBE=1 imprime o tempo até o primeiro quadro
        // da sobreposição e a memória nesse momento; depois sai.
        if (!probe.isEmpty()) {
            for (QWindow *w : QGuiApplication::topLevelWindows()) {
                auto *qw = qobject_cast<QQuickWindow *>(w);
                if (!qw)
                    continue;
                QObject::connect(qw, &QQuickWindow::frameSwapped, qw, [&, capturedAt] {
                    QTextStream(stdout) << "PROBE backend " << session.backend()
                                        << " captura_ms " << capturedAt
                                        << " primeiro_quadro_ms " << startup.elapsed()
                                        << " imagem " << session.imageWidth() << "x" << session.imageHeight()
                                        << " " << memoryReport() << Qt::endl;
                    QTimer::singleShot(qEnvironmentVariableIntValue("PSHOT_BENCH_LINGER"), qApp, &QCoreApplication::quit);
                }, Qt::SingleShotConnection);
                break;
            }
        }
    });

    // Fim da captura: fecha a interface e libera tudo. Se a imagem foi copiada, o processo
    // continua em segundo plano só com o PNG, até outra coisa ser copiada (ver ClipboardKeeper).
    QObject::connect(&session, &Session::finished, &app, [&](bool clipboardInUse) {
        QTimer::singleShot(0, &app, [&, clipboardInUse] {
            if (engine) {
                for (QWindow *w : QGuiApplication::topLevelWindows())
                    w->hide();
                delete engine;
                engine = nullptr;
            }
            session.release();
            lock.unlock();
            ::malloc_trim(0);   // devolve ao sistema a memória da captura
            if (!clipboardInUse) {
                QCoreApplication::quit();
                return;
            }
            // O auxiliar assume a área de transferência; se não der, este processo a guarda
            if (helperSupported()
                && ClipboardHolder::spawn(QCoreApplication::applicationFilePath(), clipboard.png()) > 0) {
                QCoreApplication::quit();
                return;
            }
            if (qEnvironmentVariableIsSet("PSHOT_REPORT_MEMORY"))
                QTextStream(stdout) << "MEMORIA_APOS_COPIAR " << memoryReport() << Qt::endl;
            // Sem o auxiliar, este processo vira o de retenção: mesma regra da vaga única
            holderSlot.reset(ClipboardHolder::claimSlot());
            clipboard.keepAlive();
        });
    });
    QObject::connect(&clipboard, &ClipboardKeeper::released, &app, &QCoreApplication::quit);

    capture.start();
    const int rc = app.exec();
    delete engine;
    return rc;
}
