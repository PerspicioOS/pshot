// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include <QtTest>

#include "core/annotation.h"

namespace {
// Imagem com conteúdo "secreto": cada pixel diferente, para detectar sobras do original
QImage secretImage(int w = 200, int h = 120)
{
    QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            img.setPixel(x, y, qRgb((x * 7 + y) % 256, (y * 13) % 256, (x * y) % 256));
    return img;
}
Annotation shape(Annotation::Kind k, QPointF a, QPointF b, qreal w = 4)
{
    Annotation an;
    an.kind = k;
    an.points = {a, b};
    an.width = w;
    an.color = Qt::red;
    return an;
}
}   // namespace

class TstAnnotation : public QObject
{
    Q_OBJECT
private slots:
    void redactReplacesEveryPixel()
    {
        AnnotationDocument doc;
        doc.reset(secretImage());
        // Bordas fracionárias: pixels cobertos só em parte também têm de virar preto
        QVERIFY(doc.add(shape(Annotation::Redact, {20.4, 10.6}, {90.3, 60.2})));
        const QImage out = doc.exportRegion(QRect(0, 0, 200, 120));
        const QRect covered = QRectF(QPointF(20.4, 10.6), QPointF(90.3, 60.2)).toAlignedRect();
        for (int y = covered.top(); y <= covered.bottom(); ++y)
            for (int x = covered.left(); x <= covered.right(); ++x)
                QCOMPARE(out.pixel(x, y), qRgb(0, 0, 0));
        // Fora da tarja nada muda
        QCOMPARE(out.pixel(5, 5), secretImage().pixel(5, 5));
        QCOMPARE(out.pixel(covered.right() + 1, 30), secretImage().pixel(covered.right() + 1, 30));
    }

    void redactSurvivesUndoRedo()
    {
        AnnotationDocument doc;
        doc.reset(secretImage());
        doc.add(shape(Annotation::Redact, {10, 10}, {50, 50}));
        QVERIFY(doc.undo());
        QCOMPARE(doc.composite().pixel(20, 20), secretImage().pixel(20, 20));
        QVERIFY(doc.redo());
        QCOMPARE(qRgb(0, 0, 0), doc.exportRegion(QRect(0, 0, 200, 120)).pixel(20, 20));
    }

    void pixelateMakesFlatBlocks()
    {
        AnnotationDocument doc;
        doc.reset(secretImage());
        QVERIFY(doc.add(shape(Annotation::Pixelate, {40, 20}, {120, 100}, 10)));
        const QImage out = doc.composite();
        // Dentro de cada bloco 10×10 todos os pixels são iguais
        for (int by = 20; by + 10 <= 100; by += 10)
            for (int bx = 40; bx + 10 <= 120; bx += 10) {
                const QRgb c = out.pixel(bx, by);
                for (int y = by; y < by + 10; ++y)
                    for (int x = bx; x < bx + 10; ++x)
                        QCOMPARE(out.pixel(x, y), c);
            }
        QCOMPARE(out.pixel(10, 10), secretImage().pixel(10, 10));
    }

    void undoRedoStack()
    {
        AnnotationDocument doc;
        doc.reset(secretImage());
        QVERIFY(!doc.canUndo());
        doc.add(shape(Annotation::Rect, {10, 10}, {60, 60}));
        doc.add(shape(Annotation::Ellipse, {70, 10}, {120, 60}));
        QCOMPARE(doc.count(), 2);
        QVERIFY(doc.undo());
        QVERIFY(doc.canRedo());
        QCOMPARE(doc.count(), 1);
        // Nova alteração depois de desfazer limpa o refazer
        doc.add(shape(Annotation::Arrow, {10, 100}, {100, 80}));
        QVERIFY(!doc.canRedo());
        QVERIFY(doc.undo());
        QVERIFY(doc.undo());
        QCOMPARE(doc.composite(), doc.base());
        QVERIFY(!doc.undo());
    }

    void emptyShapesAreIgnored()
    {
        AnnotationDocument doc;
        doc.reset(secretImage());
        QVERIFY(!doc.add(shape(Annotation::Rect, {10, 10}, {11, 11})));
        Annotation t;
        t.kind = Annotation::Text;
        t.points = {QPointF(5, 5)};
        t.text = QStringLiteral("   ");
        QVERIFY(!doc.add(t));
        QCOMPARE(doc.count(), 0);
    }

    void drawingToolsChangePixels()
    {
        const QList<Annotation::Kind> kinds = {Annotation::Pen, Annotation::Arrow, Annotation::Rect,
                                               Annotation::Ellipse, Annotation::Highlight};
        for (Annotation::Kind k : kinds) {
            AnnotationDocument doc;
            QImage white(200, 120, QImage::Format_ARGB32_Premultiplied);
            white.fill(Qt::white);
            doc.reset(white);
            Annotation a = shape(k, {20, 20}, {150, 90}, 6);
            if (k == Annotation::Pen || k == Annotation::Highlight)
                a.points = {QPointF(20, 20), QPointF(80, 60), QPointF(150, 90)};
            QVERIFY(doc.add(a));
            QVERIFY2(doc.composite() != white, qPrintable(QString::number(int(k))));
        }
        Annotation t;
        t.kind = Annotation::Text;
        t.points = {QPointF(10, 10)};
        t.text = QStringLiteral("Olá\nmundo");
        t.fontPx = 24;
        t.color = Qt::black;
        AnnotationDocument doc;
        QImage white(200, 120, QImage::Format_ARGB32_Premultiplied);
        white.fill(Qt::white);
        doc.reset(white);
        QVERIFY(doc.add(t));
        QVERIFY(doc.composite() != white);
    }

    void exportIsOpaqueAndClipped()
    {
        AnnotationDocument doc;
        doc.reset(secretImage());
        const QImage out = doc.exportRegion(QRect(150, 100, 100, 100));
        QCOMPARE(out.size(), QSize(50, 20));
        QVERIFY(!out.hasAlphaChannel());
        QCOMPARE(out.pixel(0, 0), secretImage().pixel(150, 100));
        QVERIFY(doc.exportRegion(QRect(500, 500, 10, 10)).isNull());
    }

    void kindNames()
    {
        bool ok = false;
        QCOMPARE(Annotation::kindFromName(QStringLiteral("redact"), &ok), Annotation::Redact);
        QVERIFY(ok);
        Annotation::kindFromName(QStringLiteral("crop"), &ok);
        QVERIFY(!ok);
    }
};

QTEST_MAIN(TstAnnotation)
#include "tst_annotation.moc"
