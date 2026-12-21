// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "ui/iconprovider.h"

#include <QColor>
#include <QFile>
#include <QHash>
#include <QPainter>
#include <QSvgRenderer>

IconProvider::IconProvider()
    : QQuickImageProvider(QQuickImageProvider::Image)
{
}

QImage IconProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    // id = "nome/#rrggbb" (ou "nome/#aarrggbb")
    const int slash = id.indexOf(QLatin1Char('/'));
    const QString name = slash < 0 ? id : id.left(slash);
    QColor color = slash < 0 ? QColor(Qt::black) : QColor(id.mid(slash + 1));
    if (!color.isValid())
        color = Qt::black;

    const QSize out = requestedSize.isValid() && !requestedSize.isEmpty() ? requestedSize : QSize(24, 24);
    QImage img(out, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    // Os SVGs são poucos e pequenos: lidos uma vez e guardados
    static QHash<QString, QByteArray> cache;
    QByteArray svg = cache.value(name);
    if (svg.isEmpty()) {
        QFile f(QStringLiteral(":/pshot/icons/%1.svg").arg(name));
        if (f.open(QIODevice::ReadOnly))
            svg = f.readAll();
        cache.insert(name, svg);
    }
    if (!svg.isEmpty()) {
        // Cor sólida no SVG; a transparência (se houver) é aplicada na pintura
        svg.replace("currentColor", color.name(QColor::HexRgb).toLatin1());
        QSvgRenderer renderer(svg);
        QPainter p(&img);
        p.setOpacity(color.alphaF());
        renderer.render(&p, QRectF(QPointF(0, 0), QSizeF(out)));
    }
    if (size)
        *size = out;
    return img;
}
