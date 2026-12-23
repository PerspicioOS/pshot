// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include <QtTest>

#include "core/capture.h"
#include "core/frame.h"

class TstCapture : public QObject
{
    Q_OBJECT
private slots:
    // Dados no formato que o KWin ScreenShot2 entrega pelo pipe (linhas com "stride" bytes)
    void rawFromKWin()
    {
        const int w = 5, h = 3, stride = 24;   // 20 bytes de pixels + 4 de enchimento por linha
        QByteArray data(stride * h, '\0');
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const quint32 px = 0xFF000000u | quint32(x * 40) << 16 | quint32(y * 80) << 8;
                memcpy(data.data() + y * stride + x * 4, &px, 4);
            }
        QVariantMap meta{{QStringLiteral("type"), QStringLiteral("raw")},
                         {QStringLiteral("width"), w}, {QStringLiteral("height"), h},
                         {QStringLiteral("stride"), stride},
                         {QStringLiteral("format"), int(QImage::Format_ARGB32_Premultiplied)}};
        const QImage img = ScreenCapture::imageFromRaw(data, meta);
        QCOMPARE(img.size(), QSize(w, h));
        QCOMPARE(img.pixel(4, 2), qRgb(160, 160, 0));

        QString err;
        QVERIFY(ScreenCapture::imageFromRaw(data.left(30), meta, &err).isNull());
        QVERIFY(!err.isEmpty());
        meta[QStringLiteral("format")] = 9999;
        QVERIFY(ScreenCapture::imageFromRaw(data, meta).isNull());
    }

    void hiDpiMapping()
    {
        CapturedFrame f;
        f.workspace = QRect(0, 0, 1920 + 1366, 1080);   // dois monitores lado a lado
        f.image = QImage(QSize(f.workspace.width() * 2, 2160), QImage::Format_RGB32);
        f.scale = CapturedFrame::scaleFor(f.image.size(), f.workspace);
        QCOMPARE(f.scale, 2.0);
        QCOMPARE(f.logicalToImage(QPointF(1920, 100)), QPointF(3840, 200));
        QCOMPARE(f.imageToLogical(QRectF(3840, 0, 200, 100)), QRectF(1920, 0, 100, 50));

        // Monitor à esquerda com coordenada negativa
        f.workspace = QRect(-1366, 0, 1366 + 1920, 1080);
        f.image = QImage(f.workspace.size(), QImage::Format_RGB32);
        f.scale = CapturedFrame::scaleFor(f.image.size(), f.workspace);
        QCOMPARE(f.logicalToImage(QPointF(0, 0)), QPointF(1366, 0));
    }

    void fromFile()
    {
        QTemporaryDir dir;
        QImage src(QGuiApplication::primaryScreen()->geometry().size(), QImage::Format_RGB32);
        src.fill(QColor(1, 2, 3));
        const QString path = dir.filePath(QStringLiteral("s.png"));
        QVERIFY(src.save(path));
        qputenv("PSHOT_CAPTURE_FILE", path.toLocal8Bit());
        ScreenCapture cap;
        QSignalSpy ok(&cap, &ScreenCapture::finished);
        cap.start();
        QCOMPARE(ok.count(), 1);
        const CapturedFrame f = ok.first().first().value<CapturedFrame>();
        QCOMPARE(f.backend, QStringLiteral("file"));
        QCOMPARE(f.image.pixel(0, 0), qRgb(1, 2, 3));
        QCOMPARE(f.scale, 1.0);
        qunsetenv("PSHOT_CAPTURE_FILE");
    }
};

QTEST_MAIN(TstCapture)
#include "tst_capture.moc"
