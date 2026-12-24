// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once
#include <QByteArray>
#include <QClipboard>
#include <QImage>
#include <QObject>
#include <QTimer>

// Coloca a captura na área de transferência e a mantém disponível depois que a interface fecha.
//
// No Wayland (e no X11) quem copiou é que entrega os dados quando outro programa cola. Por
// isso, depois de copiar, o PShot fecha a interface, libera a captura e as alterações, e
// continua rodando em segundo plano só com o PNG na memória, até que outra coisa seja copiada
// (ou que o Klipper, o gerenciador da área de transferência do KDE, assuma a imagem). Então sai.
//
// Com o KF6GuiAddons (KSystemClipboard) isso funciona sem foco no Wayland. Sem ele, o Wayland
// só avisa mudanças à janela com foco; nesse caso o processo espera no máximo fallbackLifetime.
class ClipboardKeeper : public QObject
{
    Q_OBJECT
public:
    explicit ClipboardKeeper(QObject *parent = nullptr);

    bool copy(const QImage &image);      // true se a área de transferência aceitou
    bool copyPng(const QByteArray &png); // mesma coisa, com o PNG já pronto (processo auxiliar)
    QByteArray png() const { return m_png; }
    void keepAlive();                    // a interface fechou: sai quando perder a posse

    static constexpr int fallbackLifetimeMs = 30 * 60 * 1000;
    // Tipo interno que identifica os dados DESTA cópia. É único por cópia (leva um código
    // aleatório): com um tipo fixo, uma cópia nova do PShot parecia "ainda nossa" para o
    // processo da cópia anterior, que nunca encerrava (BUG-001).
    QString markerFormat() const;
    static QString markerPrefix();
    int pngSize() const { return m_png.size(); }

signals:
    void released();                     // outra coisa foi copiada: pode encerrar

private:
    void clipboardChanged();
    void clipboardModeChanged(QClipboard::Mode mode);
    bool stillOwned() const;

    QByteArray m_png;
    QByteArray m_token;
    bool m_waiting = false;
    QTimer m_lifetime;
};
