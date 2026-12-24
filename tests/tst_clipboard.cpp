// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
//
// Regressão do BUG-001 (0.1.1): cada cópia deixava um "pshot --hold-clipboard" rodando para
// sempre. Aqui se confere (1) que o dono de uma cópia percebe quando outra cópia do PShot ou
// outro programa ocupa a área de transferência e (2) que nunca há mais de um processo de
// retenção, mesmo quando o aviso de mudança não chega (caso da plataforma "offscreen", em que
// cada processo só enxerga a própria área de transferência).
#include <QtTest>

#include <QClipboard>
#include <QLockFile>
#include <QMimeData>

#include <csignal>
#include <sys/wait.h>
#include <unistd.h>

#include "core/clipboardholder.h"
#include "core/clipboardkeeper.h"

namespace {
QImage sample(int w = 40, int h = 30)
{
    QImage img(w, h, QImage::Format_RGB32);
    img.fill(QColor(18, 165, 148));
    return img;
}

// true se o filho terminou dentro do prazo (e o recolhe, para não virar zumbi)
bool waitExit(pid_t pid, int ms)
{
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms) {
        int status = 0;
        const pid_t r = ::waitpid(pid, &status, WNOHANG);
        if (r == pid || (r < 0 && errno == ECHILD))
            return true;
        QThread::msleep(20);
    }
    return false;
}
bool alive(pid_t pid)
{
    return ::waitpid(pid, nullptr, WNOHANG) == 0;
}
}   // namespace

class TstClipboard : public QObject
{
    Q_OBJECT
    QTemporaryDir m_runtime;
    QList<pid_t> m_spawned;   // todos os processos criados, encerrados no fim mesmo se o teste falhar

private slots:
    void initTestCase()
    {
        QVERIFY(m_runtime.isValid());
        // Vaga e processos de teste numa pasta só deste teste (não mexe na sessão real)
        qputenv("XDG_RUNTIME_DIR", m_runtime.path().toLocal8Bit());
        qputenv("QT_QPA_PLATFORM", "offscreen");
    }

    void markerIsUniquePerCopy()
    {
        ClipboardKeeper a, b;
        QVERIFY(a.copy(sample()));
        QVERIFY(b.copy(sample()));
        QVERIFY(a.markerFormat().startsWith(ClipboardKeeper::markerPrefix()));
        QVERIFY(a.markerFormat() != b.markerFormat());
        const QString first = a.markerFormat();
        QVERIFY(a.copy(sample()));                 // nova cópia, novo código
        QVERIFY(a.markerFormat() != first);
    }

    // O cenário do BUG-001 dentro de um processo: a cópia anterior tem de se soltar
    void newerPShotCopyReleasesOlder()
    {
        ClipboardKeeper older, newer;
        QSignalSpy olderReleased(&older, &ClipboardKeeper::released);
        QSignalSpy newerReleased(&newer, &ClipboardKeeper::released);
        QVERIFY(older.copy(sample()));
        older.keepAlive();
        QCOMPARE(olderReleased.count(), 0);       // a própria cópia não conta como perda

        QVERIFY(newer.copy(sample(50, 50)));
        newer.keepAlive();
        QTRY_COMPARE(olderReleased.count(), 1);
        QCOMPARE(newerReleased.count(), 0);
        QVERIFY(older.png().isEmpty());            // liberou a imagem

        // A imagem nova continua colável
        const QImage pasted = QImage::fromData(QGuiApplication::clipboard()->mimeData()->data(QStringLiteral("image/png")));
        QCOMPARE(pasted.size(), QSize(50, 50));
    }

    void otherProgramReleases()
    {
        ClipboardKeeper keeper;
        QSignalSpy released(&keeper, &ClipboardKeeper::released);
        QVERIFY(keeper.copy(sample()));
        keeper.keepAlive();
        QGuiApplication::clipboard()->setText(QStringLiteral("outro programa"));
        QTRY_COMPARE(released.count(), 1);
        QGuiApplication::clipboard()->setText(QStringLiteral("de novo"));
        QTest::qWait(50);
        QCOMPARE(released.count(), 1);             // avisa uma vez só
    }

    void holderIdentification()
    {
        QVERIFY(!ClipboardHolder::isHolderProcess(::getpid()));
        QVERIFY(!ClipboardHolder::isHolderProcess(1));
        QVERIFY(!ClipboardHolder::isHolderProcess(0));
        QVERIFY(!ClipboardHolder::isHolderProcess(::getppid()));   // processo comum: nunca
    }

    // O sintoma relatado: três cópias seguidas não podem deixar três processos
    void atMostOneHolderProcess()
    {
        const QByteArray png = [] {
            QByteArray b;
            QBuffer buf(&b);
            buf.open(QIODevice::WriteOnly);
            sample().save(&buf, "PNG");
            return b;
        }();
        QList<pid_t> pids;
        for (int i = 0; i < 3; ++i) {
            const pid_t pid = ClipboardHolder::spawn(QStringLiteral(PSHOT_EXE), png);
            QVERIFY2(pid > 0, "o processo de retenção não confirmou a cópia");
            pids << pid;
            m_spawned << pid;
            // O anterior sai assim que o novo assume a vaga
            if (i > 0)
                QVERIFY2(waitExit(pids.at(i - 1), 4000), "o processo de retenção anterior continuou rodando");
        }
        QVERIFY(alive(pids.last()));
        // Marcado como processo de retenção (o teste não é o executável pshot, então confere o nome)
        QFile comm(QStringLiteral("/proc/%1/comm").arg(pids.last()));
        QVERIFY(comm.open(QIODevice::ReadOnly));
        QCOMPARE(comm.readAll().trimmed(), QByteArray(ClipboardHolder::kHolderName));
        int running = 0;
        for (pid_t p : pids)
            running += alive(p) ? 1 : 0;
        QCOMPARE(running, 1);

        // A vaga é do último; quando ele termina, ela fica livre
        QLockFile probe(ClipboardHolder::slotPath());
        QVERIFY(!probe.tryLock(0));
        ::kill(pids.last(), SIGTERM);
        QVERIFY(waitExit(pids.last(), 4000));
        QVERIFY(probe.tryLock(2000));
    }

    void cleanupTestCase()
    {
        for (pid_t p : std::as_const(m_spawned)) {
            if (alive(p)) {
                ::kill(p, SIGKILL);
                waitExit(p, 2000);
            }
        }
    }

    void spawnFailureLeavesNothing()
    {
        QCOMPARE(ClipboardHolder::spawn(QStringLiteral(PSHOT_EXE), QByteArray()), pid_t(0));
        QCOMPARE(ClipboardHolder::spawn(QStringLiteral("/caminho/que/nao/existe"), QByteArray("x")), pid_t(0));
    }
};

QTEST_MAIN(TstClipboard)
#include "tst_clipboard.moc"
