// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "core/frame.h"

#include <QtMath>

QPointF CapturedFrame::logicalToImage(const QPointF &p) const
{
    return (p - QPointF(workspace.topLeft())) * scale;
}

QRectF CapturedFrame::logicalToImage(const QRectF &r) const
{
    return QRectF(logicalToImage(r.topLeft()), r.size() * scale);
}

QPointF CapturedFrame::imageToLogical(const QPointF &p) const
{
    return p / scale + QPointF(workspace.topLeft());
}

QRectF CapturedFrame::imageToLogical(const QRectF &r) const
{
    return QRectF(imageToLogical(r.topLeft()), r.size() / scale);
}

qreal CapturedFrame::scaleFor(const QSize &imageSize, const QRect &workspace)
{
    if (imageSize.isEmpty() || workspace.isEmpty())
        return 1.0;
    // Largura e altura dão a mesma escala; a média só absorve arredondamentos do compositor
    const qreal sx = qreal(imageSize.width()) / workspace.width();
    const qreal sy = qreal(imageSize.height()) / workspace.height();
    return (sx + sy) / 2.0;
}

QImage CapturedFrame::normalized(const QImage &img)
{
    if (img.isNull())
        return img;
    switch (img.format()) {
    case QImage::Format_RGB32:
    case QImage::Format_ARGB32_Premultiplied:
        return img;
    default:
        return img.hasAlphaChannel() ? img.convertToFormat(QImage::Format_ARGB32_Premultiplied)
                                     : img.convertToFormat(QImage::Format_RGB32);
    }
}
