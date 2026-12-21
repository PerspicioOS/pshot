// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "core/exporter.h"

#include <QBuffer>
#include <QDir>
#include <QFileInfo>
#include <QImageWriter>
#include <QSaveFile>

namespace Exporter {

QStringList availableFormats()
{
    const QList<QByteArray> sys = QImageWriter::supportedImageFormats();
    QStringList out;
    if (sys.contains("png"))
        out << QStringLiteral("png");
    if (sys.contains("jpeg") || sys.contains("jpg"))
        out << QStringLiteral("jpg");
    if (sys.contains("webp"))
        out << QStringLiteral("webp");
    return out;
}

bool isAvailable(const QString &format)
{
    return availableFormats().contains(format);
}

QString formatForPath(const QString &path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix == QLatin1String("png"))
        return QStringLiteral("png");
    if (suffix == QLatin1String("jpg") || suffix == QLatin1String("jpeg"))
        return QStringLiteral("jpg");
    if (suffix == QLatin1String("webp"))
        return QStringLiteral("webp");
    return {};
}

QString extensionFor(const QString &format)
{
    if (format == QLatin1String("jpg") || format == QLatin1String("webp"))
        return format;
    return QStringLiteral("png");
}

QStringList dialogFilters()
{
    QStringList f;
    for (const QString &fmt : availableFormats()) {
        if (fmt == QLatin1String("png"))
            f << QStringLiteral("Imagem PNG (*.png)");
        else if (fmt == QLatin1String("jpg"))
            f << QStringLiteral("Imagem JPEG (*.jpg *.jpeg)");
        else if (fmt == QLatin1String("webp"))
            f << QStringLiteral("Imagem WebP (*.webp)");
    }
    return f;
}

QString formatForFilter(const QString &filter)
{
    if (filter.contains(QLatin1String("*.jpg")))
        return QStringLiteral("jpg");
    if (filter.contains(QLatin1String("*.webp")))
        return QStringLiteral("webp");
    return QStringLiteral("png");
}

QString uniqueFileName(const QString &directory, const QString &format, const QDateTime &when)
{
    const QString base = QStringLiteral("Captura de tela ")
                         + when.toString(QStringLiteral("yyyy-MM-dd HH-mm-ss"));
    const QString ext = extensionFor(format);
    const QDir dir(directory);
    QString name = base + QLatin1Char('.') + ext;
    for (int n = 2; dir.exists(name) && n < 10000; ++n)
        name = QStringLiteral("%1 (%2).%3").arg(base).arg(n).arg(ext);
    return dir.filePath(name);
}

bool write(const QImage &image, const QString &path, const QString &format, int quality, QString *error)
{
    auto fail = [error](const QString &msg) {
        if (error)
            *error = msg;
        return false;
    };
    if (image.isNull())
        return fail(QStringLiteral("Não há imagem para salvar."));
    if (!isAvailable(format))
        return fail(QStringLiteral("O formato %1 não está disponível neste sistema.").arg(format.toUpper()));

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return fail(QStringLiteral("Não foi possível gravar em %1: %2").arg(path, file.errorString()));

    QImageWriter writer(&file, format == QLatin1String("jpg") ? QByteArrayLiteral("jpeg") : format.toLatin1());
    if (format == QLatin1String("jpg") || format == QLatin1String("webp"))
        writer.setQuality(qBound(1, quality, 100));
    if (!writer.write(image)) {
        file.cancelWriting();
        return fail(QStringLiteral("Falha ao gravar a imagem: %1").arg(writer.errorString()));
    }
    if (!file.commit())
        return fail(QStringLiteral("Não foi possível concluir a gravação: %1").arg(file.errorString()));
    return true;
}

QByteArray encodePng(const QImage &image)
{
    QByteArray bytes;
    QBuffer buf(&bytes);
    buf.open(QIODevice::WriteOnly);
    QImageWriter writer(&buf, "png");
    // No PNG do Qt, "qualidade" alta = menos compressão = mais rápido (a área de
    // transferência quer a imagem já; o arquivo salvo usa a compressão padrão)
    writer.setQuality(80);
    writer.write(image);
    return bytes;
}

}   // namespace Exporter
