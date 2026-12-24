// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "core/clipboardholder.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QStandardPaths>
#include <QThread>

#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <poll.h>
#include <spawn.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <unistd.h>

extern char **environ;

// O Debian 13 (glibc 2.41) tem tudo isto; as definições abaixo só servem para compilar com
// bibliotecas C antigas (ambiente de testes). Os valores são os do kernel/glibc.
#ifndef MFD_CLOEXEC
#define MFD_CLOEXEC 0x0001U
static int memfd_create(const char *name, unsigned int flags)
{
    return int(::syscall(SYS_memfd_create, name, flags));
}
#endif
#ifndef POSIX_SPAWN_SETSID
#define POSIX_SPAWN_SETSID 0x80
#endif

namespace ClipboardHolder {

pid_t spawn(const QString &exe, const QByteArray &png, int timeoutMs)
{
    if (png.isEmpty())
        return 0;
    const int mfd = memfd_create("pshot-clipboard", MFD_CLOEXEC);
    if (mfd < 0)
        return 0;
    for (qint64 off = 0; off < png.size();) {
        const ssize_t n = ::write(mfd, png.constData() + off, size_t(png.size() - off));
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0) {
            ::close(mfd);
            return 0;
        }
        off += n;
    }
    ::lseek(mfd, 0, SEEK_SET);
    int st[2];
    if (::pipe2(st, O_CLOEXEC) != 0) {
        ::close(mfd);
        return 0;
    }

    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    posix_spawn_file_actions_adddup2(&fa, mfd, kDataFd);      // dup2 tira o CLOEXEC da cópia
    posix_spawn_file_actions_adddup2(&fa, st[1], kStatusFd);
    posix_spawnattr_t attr;
    posix_spawnattr_init(&attr);
    posix_spawnattr_setflags(&attr, POSIX_SPAWN_SETSID);      // independente do terminal/atalho

    const QByteArray path = exe.toLocal8Bit();
    char arg1[] = "--hold-clipboard";
    char *argv[] = {const_cast<char *>(path.constData()), arg1, nullptr};
    pid_t pid = 0;
    const int rc = ::posix_spawn(&pid, path.constData(), &fa, &attr, argv, environ);
    posix_spawn_file_actions_destroy(&fa);
    posix_spawnattr_destroy(&attr);
    ::close(mfd);
    ::close(st[1]);
    if (rc != 0) {
        ::close(st[0]);
        return 0;
    }
    pollfd p{st[0], POLLIN, 0};
    char ok = 0;
    const bool ready = ::poll(&p, 1, timeoutMs) == 1 && ::read(st[0], &ok, 1) == 1 && ok == '1';
    ::close(st[0]);
    if (!ready) {
        ::kill(pid, SIGTERM);   // não assumiu: não deixa processo sobrando
        return 0;
    }
    return pid;
}

QByteArray readPng()
{
    QByteArray png;
    char buf[65536];
    for (;;) {
        const ssize_t n = ::read(kDataFd, buf, sizeof buf);
        if (n > 0)
            png.append(buf, n);
        else if (n < 0 && errno == EINTR)
            continue;
        else
            break;
    }
    ::close(kDataFd);
    return png;
}

void reportStatus(bool ok)
{
    const char status = ok ? '1' : '0';
    (void)!::write(kStatusFd, &status, 1);
    ::close(kStatusFd);
}

QString slotPath()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (dir.isEmpty())
        dir = QDir::tempPath();
    return QDir(dir).filePath(QStringLiteral("pshot-clipboard.lock"));
}

void markAsHolder()
{
    ::prctl(PR_SET_NAME, kHolderName, 0, 0, 0);
}

bool isHolderProcess(pid_t pid)
{
    if (pid <= 0 || pid == ::getpid())
        return false;
    QFile comm(QStringLiteral("/proc/%1/comm").arg(pid));
    if (!comm.open(QIODevice::ReadOnly) || comm.readAll().trimmed() != kHolderName)
        return false;
    // Mesmo executável: nunca encerra outro programa
    const QString mine = QFileInfo(QStringLiteral("/proc/self/exe")).canonicalFilePath();
    const QString theirs = QFileInfo(QStringLiteral("/proc/%1/exe").arg(pid)).canonicalFilePath();
    return !mine.isEmpty() && mine == theirs;
}

QLockFile *claimSlot()
{
    markAsHolder();
    auto *lock = new QLockFile(slotPath());
    lock->setStaleLockTime(0);   // a vaga só vale enquanto o dono estiver vivo (checado pelo PID)
    if (lock->tryLock(0))
        return lock;

    qint64 pid = 0;
    QString host, app;
    if (lock->getLockInfo(&pid, &host, &app) && isHolderProcess(pid_t(pid)))
        ::kill(pid_t(pid), SIGTERM);

    // Espera o anterior sair (normalmente milissegundos). O QLockFile reconhece a vaga de um
    // processo que não existe mais e a libera.
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < 3000) {
        if (lock->tryLock(0))
            return lock;
        QThread::msleep(20);
    }
    return lock;   // sem a vaga: segue funcionando (a imagem já foi assumida)
}

}   // namespace ClipboardHolder
