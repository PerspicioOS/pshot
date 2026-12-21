// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once
#include <QColor>
#include <QQuickPaintedItem>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Prévia da alteração que está sendo desenhada (antes de soltar o mouse), em coordenadas
// da janela. Usa o mesmo código de desenho da imagem final (AnnotationDocument::paint).
class LiveLayer : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString tool READ tool WRITE setTool NOTIFY changed)
    Q_PROPERTY(QVariantList points READ points WRITE setPoints NOTIFY changed)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY changed)
    Q_PROPERTY(qreal size READ size WRITE setSize NOTIFY changed)   // espessura em unidades lógicas

public:
    explicit LiveLayer(QQuickItem *parent = nullptr);
    void paint(QPainter *painter) override;

    QString tool() const { return m_tool; }
    void setTool(const QString &t);
    QVariantList points() const { return m_points; }
    void setPoints(const QVariantList &p);
    QColor color() const { return m_color; }
    void setColor(const QColor &c);
    qreal size() const { return m_size; }
    void setSize(qreal s);

    Q_INVOKABLE void append(qreal x, qreal y);   // acrescenta um ponto ao traço livre
    Q_INVOKABLE void clear();

signals:
    void changed();

private:
    QString m_tool;
    QVariantList m_points;
    QColor m_color = Qt::red;
    qreal m_size = 4;
};
