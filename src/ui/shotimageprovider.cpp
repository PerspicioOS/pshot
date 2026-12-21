// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "ui/shotimageprovider.h"

#include "app/session.h"

ShotImageProvider::ShotImageProvider()
    : QQuickImageProvider(QQuickImageProvider::Image)
{
}

QImage ShotImageProvider::requestImage(const QString &, QSize *size, const QSize &)
{
    Session *s = Session::instance();
    const QImage img = s ? s->composite() : QImage();
    if (size)
        *size = img.size();
    return img;
}
