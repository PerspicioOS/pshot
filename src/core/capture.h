// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once
#include <QByteArray>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QVariantMap>

#include "core/frame.h"

class QSocketNotifier;
class QDBusPendingCallWatcher;

// Captura a área de trabalho inteira, sem burlar a segurança do Wayland. Ordem:
//
//  1. KWin ScreenShot2 (D-Bus org.kde.KWin.ScreenShot2): o caminho do KDE, sem diálogo.
//     É uma interface restrita: o KWin só atende programas cujo .desktop instalado declara
//     X-KDE-DBUS-Restricted-Interfaces=org.kde.KWin.ScreenShot2 e cujo Exec= aponta para o
//     executável que chama (/usr/bin/pshot). Rodando da pasta de compilação, o KWin recusa.
//  2. Portal XDG (org.freedesktop.portal.Screenshot): autorizado pelo próprio sistema; o KDE
//     pode perguntar ao usuário na primeira vez.
//  3. X11 (sessão X11): leitura da tela pelo Qt.
//
// PSHOT_CAPTURE_FILE=imagem.png usa uma imagem no lugar da tela (só para testes).
class ScreenCapture : public QObject
{
    Q_OBJECT
public:
    explicit ScreenCapture(QObject *parent = nullptr);
    ~ScreenCapture() override;

    void start();

    // Retângulo lógico de todos os monitores
    static QRect workspaceGeometry();

    // Monta a imagem a partir dos dados crus do KWin (público para os testes)
    static QImage imageFromRaw(const QByteArray &data, const QVariantMap &meta, QString *error = nullptr);

signals:
    void finished(const CapturedFrame &frame);
    void failed(const QString &reason);

private:
    void tryKWin(const QString &method);
    void kwinReplied(QDBusPendingCallWatcher *watcher);
    void readPipe();
    void kwinMaybeDone();
    void closePipe();

    void tryPortal();
    Q_SLOT void portalResponse(uint response, const QVariantMap &results);
    void portalDone(const QImage &img);

    bool tryX11();
    bool tryFile(const QString &path);

    void deliver(const QImage &img, const QString &backend);
    void fallback(const QString &why);

    // KWin
    int m_fd = -1;
    QSocketNotifier *m_notifier = nullptr;
    QByteArray m_data;
    QVariantMap m_meta;
    bool m_gotMeta = false;
    bool m_eof = false;
    bool m_done = false;
    QTimer m_timeout;
    QString m_stage;
    QStringList m_errors;

    // Portal
    QString m_portalHandle;
};
