// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include <QtTest>

#include "app/session.h"
#include "core/settings.h"

class TstSession : public QObject
{
    Q_OBJECT
    CapturedFrame frame(qreal scale = 1.0)
    {
        CapturedFrame f;
        f.workspace = QRect(0, 0, 400, 300);
        f.image = QImage(QSize(400, 300) * scale, QImage::Format_RGB32);
        f.image.fill(Qt::white);
        f.scale = scale;
        f.backend = QStringLiteral("test");
        return f;
    }

private slots:
    void startsWithEverythingSelected()
    {
        Session s(nullptr, nullptr);
        s.setFrame(frame());
        QVERIFY(s.fullSelection());
        QCOMPARE(s.exportImage().size(), QSize(400, 300));
        QCOMPARE(s.mode(), QStringLiteral("select"));
    }

    void selectionIsClampedAndRounded()
    {
        Session s(nullptr, nullptr);
        s.setFrame(frame());
        s.setSelection(QRectF(-50, 10.4, 200, 1000));
        QCOMPARE(s.selection(), QRectF(0, 10.4, 150, 289.6));
        QCOMPARE(s.selectionPixels(), QRect(0, 10, 150, 290));
        QVERIFY(!s.fullSelection());
        s.setSelection(QRectF(100, 100, 0, 0));   // nunca fica vazia
        QCOMPARE(s.exportImage().size(), QSize(1, 1));
        s.selectAll();
        QVERIFY(s.fullSelection());
    }

    void hiDpiSizes()
    {
        Session s(nullptr, nullptr);
        s.setFrame(frame(2.0));
        s.setThickness(1);
        QCOMPARE(s.sizeFor(QStringLiteral("pen")), 8.0);         // 4 lógicos × 2
        QCOMPARE(s.sizeFor(QStringLiteral("text")), 48.0);
        QCOMPARE(s.exportImage().size(), QSize(800, 600));
    }

    void editAndExport()
    {
        QTemporaryDir dir;
        Settings settings(dir.filePath(QStringLiteral("c.conf")));
        Session s(&settings, nullptr);
        s.setFrame(frame());
        QSignalSpy rev(&s, &Session::revisionChanged);
        s.beginEdit();
        QCOMPARE(s.mode(), QStringLiteral("edit"));
        QVERIFY(s.addShape(QStringLiteral("redact"), {QPointF(10, 10), QPointF(60, 40)}));
        QVERIFY(s.addText(100, 100, QStringLiteral("PShot")));
        QVERIFY(!s.addShape(QStringLiteral("crop"), {QPointF(0, 0), QPointF(5, 5)}));
        QCOMPARE(rev.count(), 2);
        QVERIFY(s.canUndo());
        s.setSelection(QRectF(0, 0, 100, 60));
        const QImage out = s.exportImage();
        QCOMPARE(out.size(), QSize(100, 60));
        QCOMPARE(out.pixel(30, 20), qRgb(0, 0, 0));
        QCOMPARE(out.pixel(80, 50), qRgb(255, 255, 255));

        const QString path = dir.filePath(QStringLiteral("out.png"));
        QString err;
        QVERIFY2(s.saveTo(path, QStringLiteral("png"), &err), qPrintable(err));
        QCOMPARE(QImage(path).size(), QSize(100, 60));
        QCOMPARE(QImage(path).pixel(30, 20), qRgb(0, 0, 0));

        s.undo();
        s.undo();
        QVERIFY(!s.canUndo());
        QCOMPARE(s.exportImage().pixel(30, 20), qRgb(255, 255, 255));
        s.redo();
        QCOMPARE(s.exportImage().pixel(30, 20), qRgb(0, 0, 0));

        // Cor e espessura ficam guardadas para a próxima captura
        s.setColor(QColor(QStringLiteral("#3E63DD")));
        s.setThickness(2);
        QCOMPARE(settings.color(), QColor(QStringLiteral("#3E63DD")));
        QCOMPARE(settings.thickness(), 2);
    }

    void cancelAndReleaseFreeEverything()
    {
        Session s(nullptr, nullptr);
        s.setFrame(frame());
        QSignalSpy fin(&s, &Session::finished);
        s.cancel();
        s.cancel();
        QCOMPARE(fin.count(), 1);
        QCOMPARE(fin.first().first().toBool(), false);
        s.release();
        QVERIFY(s.composite().isNull());
        QVERIFY(!s.ready());
    }
};

QTEST_MAIN(TstSession)
#include "tst_session.moc"
