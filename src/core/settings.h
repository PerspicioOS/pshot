// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once
#include <QColor>
#include <QSettings>
#include <QString>

// Preferências do PShot, guardadas localmente em $XDG_CONFIG_HOME/Perspicio/PShot.conf
// (normalmente ~/.config/Perspicio/PShot.conf). Nenhuma captura é guardada aqui.
class Settings
{
public:
    Settings();                                    // arquivo padrão (XDG)
    explicit Settings(const QString &file);        // arquivo específico (testes)

    // Pasta do "Salvar" rápido (Ctrl+S). Padrão: Imagens/Capturas de tela
    QString saveDirectory() const;
    void setSaveDirectory(const QString &dir);
    static QString defaultSaveDirectory();

    // Formato do "Salvar" rápido: png (padrão), jpg ou webp
    QString format() const;
    void setFormat(const QString &format);

    int quality() const;                           // JPEG e WebP, 1–100 (padrão 92)

    // Última pasta usada no "Salvar como"
    QString lastDialogDirectory() const;
    void setLastDialogDirectory(const QString &dir);

    // Última cor e espessura das ferramentas de edição
    QColor color() const;
    void setColor(const QColor &c);
    int thickness() const;                         // 0 fino, 1 médio, 2 grosso
    void setThickness(int level);

    QString fileName() const { return m_s.fileName(); }

private:
    mutable QSettings m_s;
};
