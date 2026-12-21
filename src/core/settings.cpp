// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "core/settings.h"

#include <QDir>
#include <QStandardPaths>

#include "core/exporter.h"

Settings::Settings()
    : m_s(QStringLiteral("Perspicio"), QStringLiteral("PShot"))
{
}

Settings::Settings(const QString &file)
    : m_s(file, QSettings::IniFormat)
{
}

QString Settings::defaultSaveDirectory()
{
    QString pictures = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    if (pictures.isEmpty())
        pictures = QDir::homePath();
    return QDir(pictures).filePath(QStringLiteral("Capturas de tela"));
}

QString Settings::saveDirectory() const
{
    const QString d = m_s.value(QStringLiteral("save/directory")).toString();
    return d.isEmpty() ? defaultSaveDirectory() : d;
}

void Settings::setSaveDirectory(const QString &dir) { m_s.setValue(QStringLiteral("save/directory"), dir); }

QString Settings::format() const
{
    const QString f = m_s.value(QStringLiteral("save/format"), QStringLiteral("png")).toString().toLower();
    if ((f == QLatin1String("jpg") || f == QLatin1String("webp")) && Exporter::isAvailable(f))
        return f;
    return QStringLiteral("png");
}

void Settings::setFormat(const QString &format) { m_s.setValue(QStringLiteral("save/format"), format); }

int Settings::quality() const
{
    return qBound(1, m_s.value(QStringLiteral("save/quality"), 92).toInt(), 100);
}

QString Settings::lastDialogDirectory() const
{
    const QString d = m_s.value(QStringLiteral("save/lastDialogDirectory")).toString();
    return d.isEmpty() || !QDir(d).exists() ? saveDirectory() : d;
}

void Settings::setLastDialogDirectory(const QString &dir)
{
    m_s.setValue(QStringLiteral("save/lastDialogDirectory"), dir);
}

QColor Settings::color() const
{
    const QColor c(m_s.value(QStringLiteral("edit/color"), QStringLiteral("#E5484D")).toString());
    return c.isValid() ? c : QColor(0xE5, 0x48, 0x4D);
}

void Settings::setColor(const QColor &c) { m_s.setValue(QStringLiteral("edit/color"), c.name()); }

int Settings::thickness() const
{
    return qBound(0, m_s.value(QStringLiteral("edit/thickness"), 1).toInt(), 2);
}

void Settings::setThickness(int level) { m_s.setValue(QStringLiteral("edit/thickness"), qBound(0, level, 2)); }
