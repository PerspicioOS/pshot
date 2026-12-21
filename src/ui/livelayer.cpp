// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "ui/livelayer.h"

#include <QPainter>

#include "core/annotation.h"

LiveLayer::LiveLayer(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
}

void LiveLayer::setTool(const QString &t)
{
    if (t == m_tool)
        return;
    m_tool = t;
    emit changed();
    update();
}

void LiveLayer::setPoints(const QVariantList &p)
{
    m_points = p;
    emit changed();
    update();
}

void LiveLayer::setColor(const QColor &c)
{
    if (c == m_color)
        return;
    m_color = c;
    emit changed();
    update();
}

void LiveLayer::setSize(qreal s)
{
    if (qFuzzyCompare(s, m_size))
        return;
    m_size = s;
    emit changed();
    update();
}

void LiveLayer::append(qreal x, qreal y)
{
    m_points.append(QPointF(x, y));
    emit changed();
    update();
}

void LiveLayer::clear()
{
    if (m_points.isEmpty())
        return;
    m_points.clear();
    emit changed();
    update();
}

void LiveLayer::paint(QPainter *painter)
{
    if (m_points.isEmpty())
        return;
    bool ok = false;
    Annotation a;
    a.kind = Annotation::kindFromName(m_tool, &ok);
    if (!ok)
        return;
    for (const QVariant &v : std::as_const(m_points))
        a.points.append(v.toPointF());
    a.color = m_color;
    a.width = m_size;

    if (a.kind == Annotation::Pixelate) {
        // A pixelização de verdade só acontece ao soltar; aqui, a área com contorno tracejado
        const QRectF r = a.rect();
        if (r.isEmpty())
            return;
        painter->setRenderHint(QPainter::Antialiasing, false);
        painter->fillRect(r, QColor(128, 128, 128, 90));
        QPen pen(Qt::white, 1, Qt::DashLine);
        painter->setPen(pen);
        painter->drawRect(r.adjusted(0.5, 0.5, -0.5, -0.5));
        return;
    }
    if (a.kind == Annotation::Highlight) {
        // Na imagem o marca-texto multiplica; sobre a camada transparente, meia opacidade
        a.color.setAlphaF(0.45);
        AnnotationDocument::paint(*painter, a);
        return;
    }
    AnnotationDocument::paint(*painter, a);
}
