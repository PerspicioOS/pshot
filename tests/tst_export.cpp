// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include <QtTest>

#include "core/exporter.h"
#include "core/settings.h"

class TstExport : public QObject
{
    Q_OBJECT
private slots:
    void formats()
    {
        QVERIFY(Exporter::availableFormats().contains(QStringLiteral("png")));
        QVERIFY(Exporter::availableFormats().contains(QStringLiteral("jpg")));
        QCOMPARE(Exporter::formatForPath(QStringLiteral("/a/b.JPEG")), QStringLiteral("jpg"));
        QCOMPARE(Exporter::formatForPath(QStringLiteral("x.webp")), QStringLiteral("webp"));
        QCOMPARE(Exporter::formatForPath(QStringLiteral("x.gif")), QString());
        QCOMPARE(Exporter::formatForFilter(QStringLiteral("Imagem JPEG (*.jpg *.jpeg)")), QStringLiteral("jpg"));
    }

    void writeAndReadBack_data()
    {
        QTest::addColumn<QString>("format");
        for (const QString &f : Exporter::availableFormats())
            QTest::newRow(qPrintable(f)) << f;
    }
    void writeAndReadBack()
    {
        QFETCH(QString, format);
        QTemporaryDir dir;
        QImage img(64, 40, QImage::Format_RGB32);
        img.fill(QColor(20, 120, 200));
        const QString path = dir.filePath(QStringLiteral("t.") + Exporter::extensionFor(format));
        QString err;
        QVERIFY2(Exporter::write(img, path, format, 92, &err), qPrintable(err));
        const QImage back(path);
        QCOMPARE(back.size(), img.size());
        if (format == QLatin1String("png"))
            QCOMPARE(back.convertToFormat(QImage::Format_RGB32), img);
    }

    void uniqueNames()
    {
        QTemporaryDir dir;
        const QDateTime when(QDate(2026, 12, 20), QTime(20, 35, 12));
        const QString first = Exporter::uniqueFileName(dir.path(), QStringLiteral("png"), when);
        QCOMPARE(QFileInfo(first).fileName(), QStringLiteral("Captura de tela 2026-12-20 20-35-12.png"));
        { QFile f(first); QVERIFY(f.open(QIODevice::WriteOnly)); }
        const QString second = Exporter::uniqueFileName(dir.path(), QStringLiteral("png"), when);
        QCOMPARE(QFileInfo(second).fileName(), QStringLiteral("Captura de tela 2026-12-20 20-35-12 (2).png"));
    }

    void writeFailsCleanly()
    {
        QImage img(8, 8, QImage::Format_RGB32);
        img.fill(Qt::red);
        QString err;
        QVERIFY(!Exporter::write(img, QStringLiteral("/proc/nao-existe/x.png"), QStringLiteral("png"), 90, &err));
        QVERIFY(!err.isEmpty());
        QVERIFY(!Exporter::write(QImage(), QStringLiteral("/tmp/x.png"), QStringLiteral("png"), 90, &err));
    }

    void clipboardPng()
    {
        QImage img(30, 20, QImage::Format_RGB32);
        img.fill(Qt::green);
        const QByteArray png = Exporter::encodePng(img);
        QVERIFY(png.startsWith("\x89PNG"));
        QCOMPARE(QImage::fromData(png).convertToFormat(QImage::Format_RGB32), img);
    }

    void settingsDefaults()
    {
        QTemporaryDir dir;
        Settings s(dir.filePath(QStringLiteral("PShot.conf")));
        QCOMPARE(s.format(), QStringLiteral("png"));
        QVERIFY(s.saveDirectory().endsWith(QStringLiteral("Capturas de tela")));
        QCOMPARE(s.thickness(), 1);
        s.setThickness(7);
        QCOMPARE(s.thickness(), 2);
        s.setColor(QColor(QStringLiteral("#12A594")));
        QCOMPARE(s.color(), QColor(QStringLiteral("#12A594")));
        s.setFormat(QStringLiteral("bmp"));
        QCOMPARE(s.format(), QStringLiteral("png"));
    }
};

QTEST_MAIN(TstExport)
#include "tst_export.moc"
