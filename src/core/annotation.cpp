// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "core/annotation.h"

#include <QFont>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

QRectF Annotation::rect() const
{
    if (points.size() < 2)
        return {};
    return QRectF(points.first(), points.last()).normalized();
}

bool Annotation::isEmpty() const
{
    switch (kind) {
    case Pen:
    case Highlight:
        return points.isEmpty();
    case Text:
        return points.isEmpty() || text.trimmed().isEmpty();
    case Arrow:
        return points.size() < 2 || QLineF(points.first(), points.last()).length() < 2;
    default:
        return rect().width() < 2 || rect().height() < 2;
    }
}

Annotation::Kind Annotation::kindFromName(const QString &name, bool *ok)
{
    static const QStringList names = {
        QStringLiteral("pen"), QStringLiteral("arrow"), QStringLiteral("rect"),
        QStringLiteral("ellipse"), QStringLiteral("text"), QStringLiteral("highlight"),
        QStringLiteral("pixelate"), QStringLiteral("redact")};
    const int i = names.indexOf(name);
    if (ok)
        *ok = i >= 0;
    return i >= 0 ? Kind(i) : Pen;
}

// ---------------------------------------------------------------------------------------------

void AnnotationDocument::reset(const QImage &base)
{
    m_base = base;
    m_composite = base;
    m_items.clear();
    m_redo.clear();
}

void AnnotationDocument::clear()
{
    m_base = QImage();
    m_composite = QImage();
    m_items.clear();
    m_redo.clear();
}

bool AnnotationDocument::add(const Annotation &a)
{
    if (a.isEmpty() || m_base.isNull())
        return false;
    m_items.append(a);
    m_redo.clear();
    render(m_composite, a);   // incremental: só a nova alteração
    return true;
}

bool AnnotationDocument::undo()
{
    if (m_items.isEmpty())
        return false;
    m_redo.append(m_items.takeLast());
    rebuild();
    return true;
}

bool AnnotationDocument::redo()
{
    if (m_redo.isEmpty())
        return false;
    m_items.append(m_redo.takeLast());
    render(m_composite, m_items.last());
    return true;
}

void AnnotationDocument::rebuild()
{
    m_composite = m_base;   // cópia sob demanda (QImage é compartilhada até ser alterada)
    for (const Annotation &a : std::as_const(m_items))
        render(m_composite, a);
}

QImage AnnotationDocument::exportRegion(const QRect &region) const
{
    const QRect r = region.intersected(m_composite.rect());
    if (r.isEmpty())
        return {};
    QImage out = m_composite.copy(r);
    // Sem transparência no resultado (capturas de tela são opacas): evita PNG com canal alfa
    // e JPEG com fundo preto onde o compositor tivesse deixado alfa < 255.
    if (out.format() != QImage::Format_RGB32)
        out = out.convertToFormat(QImage::Format_RGB32);
    out.setDevicePixelRatio(1.0);
    return out;
}

void AnnotationDocument::pixelate(QImage &target, const QRect &area, int block)
{
    const QRect r = area.intersected(target.rect());
    if (r.isEmpty())
        return;
    block = qMax(2, block);
    const int cols = qMax(1, (r.width() + block - 1) / block);
    const int rows = qMax(1, (r.height() + block - 1) / block);
    // Média de cada bloco (reduz com suavização) e amplia sem suavização: blocos lisos.
    // A área inteira é reescrita, então o conteúdo original não sobra nela.
    const QImage small = target.copy(r).scaled(cols, rows, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    const QImage big = small.scaled(cols * block, rows * block, Qt::IgnoreAspectRatio, Qt::FastTransformation);
    QPainter p(&target);
    p.setCompositionMode(QPainter::CompositionMode_Source);
    p.drawImage(r.topLeft(), big, QRect(0, 0, r.width(), r.height()));
}

void AnnotationDocument::render(QImage &target, const Annotation &a)
{
    if (target.isNull() || a.isEmpty())
        return;

    if (a.kind == Annotation::Pixelate) {
        pixelate(target, a.rect().toAlignedRect(), qRound(a.width));
        return;
    }

    QPainter p(&target);
    paint(p, a);
}

void AnnotationDocument::paint(QPainter &p, const Annotation &a)
{
    if (a.isEmpty() || a.kind == Annotation::Pixelate)
        return;
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    switch (a.kind) {
    case Annotation::Redact: {
        // Retângulo alinhado aos pixels, sem suavização e substituindo (não misturando):
        // cada pixel coberto, mesmo parcialmente, vira preto opaco.
        p.setRenderHint(QPainter::Antialiasing, false);
        p.setCompositionMode(QPainter::CompositionMode_Source);
        p.fillRect(a.rect().toAlignedRect(), QColor(0, 0, 0, 255));
        break;
    }
    case Annotation::Pen:
    case Annotation::Highlight: {
        QPen pen(a.color, a.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        if (a.kind == Annotation::Highlight) {
            // Multiplicar imita um marca-texto: colore o fundo claro e mantém o texto escuro
            p.setCompositionMode(QPainter::CompositionMode_Multiply);
            pen.setCapStyle(Qt::SquareCap);
        }
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        if (a.points.size() == 1) {
            p.drawPoint(a.points.first());
        } else {
            QPainterPath path(a.points.first());
            for (int i = 1; i < a.points.size(); ++i)
                path.lineTo(a.points.at(i));
            p.drawPath(path);
        }
        break;
    }
    case Annotation::Rect:
        p.setPen(QPen(a.color, a.width, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
        p.setBrush(Qt::NoBrush);
        p.drawRect(a.rect());
        break;
    case Annotation::Ellipse:
        p.setPen(QPen(a.color, a.width));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(a.rect());
        break;
    case Annotation::Arrow: {
        const QPointF from = a.points.first();
        const QPointF to = a.points.last();
        const QLineF line(from, to);
        const qreal head = qMin(line.length(), qMax(a.width * 4.0, a.width + 10.0));
        const qreal angle = qAtan2(to.y() - from.y(), to.x() - from.x());
        const qreal spread = qDegreesToRadians(26.0);
        const QPointF left = to - QPointF(qCos(angle - spread), qSin(angle - spread)) * head;
        const QPointF right = to - QPointF(qCos(angle + spread), qSin(angle + spread)) * head;
        // A linha termina dentro da ponta, para a ponta ficar afiada
        const QPointF base = to - QPointF(qCos(angle), qSin(angle)) * head * 0.8;
        p.setPen(QPen(a.color, a.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawLine(from, base);
        p.setPen(QPen(a.color, qMax<qreal>(1.0, a.width / 2), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(a.color);
        p.drawPolygon(QPolygonF({to, left, right}));
        break;
    }
    case Annotation::Text: {
        QFont f = QGuiApplication::font();
        f.setPixelSize(qMax(4, qRound(a.fontPx)));
        p.setFont(f);
        p.setPen(a.color);
        const QFontMetricsF fm(f);
        QPointF pos = a.points.first() + QPointF(0, fm.ascent());
        for (const QString &line : a.text.split(QLatin1Char('\n'))) {
            p.drawText(pos, line);
            pos.ry() += fm.lineSpacing();
        }
        break;
    }
    default:
        break;
    }
    p.restore();
}
