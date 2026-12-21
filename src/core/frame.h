// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once
#include <QImage>
#include <QList>
#include <QMetaType>
#include <QPointF>
#include <QRect>
#include <QRectF>
#include <QString>

// Uma captura congelada da área de trabalho inteira (todos os monitores).
//
// Coordenadas:
//  - "lógicas": as do Qt/KWin (QScreen::geometry), iguais em todos os apps;
//  - "da imagem": pixels reais da captura. Com HiDPI uma unidade lógica vale `scale` pixels.
// workspace é o retângulo lógico que a imagem cobre (a união dos monitores).
struct CapturedFrame
{
    QImage image;            // sempre Format_ARGB32_Premultiplied ou RGB32
    QRect workspace;         // retângulo lógico coberto pela imagem
    qreal scale = 1.0;       // pixels da imagem por unidade lógica
    QString backend;         // "kwin", "portal", "x11", "file" (diagnóstico)

    bool isValid() const { return !image.isNull() && workspace.isValid() && scale > 0; }

    QPointF logicalToImage(const QPointF &p) const;
    QRectF logicalToImage(const QRectF &r) const;
    QPointF imageToLogical(const QPointF &p) const;
    QRectF imageToLogical(const QRectF &r) const;

    // Calcula a escala a partir do tamanho da imagem e da área lógica. Funciona para qualquer
    // origem (KWin em resolução nativa, portal, X11), inclusive monitores com escalas diferentes:
    // o compositor entrega a imagem inteira numa só escala (a maior).
    static qreal scaleFor(const QSize &imageSize, const QRect &workspace);

    // Normaliza o formato da imagem para o que o restante do PShot espera
    static QImage normalized(const QImage &img);
};

Q_DECLARE_METATYPE(CapturedFrame)
