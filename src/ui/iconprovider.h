// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once
#include <QQuickImageProvider>

// Ícones próprios do PShot (SVG de traço fino em assets/icons) na cor pedida:
//   source: "image://pshot/copy/" + Theme.text    (a cor vai no fim, ex. "#F2F3F5")
// Os SVGs usam "currentColor"; aqui ele vira a cor do tema, então os ícones seguem o tema
// claro/escuro e a cor de destaque sem precisar de duas versões de cada arquivo.
class IconProvider : public QQuickImageProvider
{
public:
    IconProvider();
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};
