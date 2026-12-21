// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once
#include <QQuickImageProvider>

// Entrega a captura (já com as alterações) ao QML: source: "image://shot/<revisão>".
// A imagem é compartilhada com a Session, sem cópia; cada janela recorta o seu monitor com
// sourceClipRect.
class ShotImageProvider : public QQuickImageProvider
{
public:
    ShotImageProvider();
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};
