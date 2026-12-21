// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "core/clipboardkeeper.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QMimeData>
#include <QRandomGenerator>

#include "core/exporter.h"

#ifdef HAVE_KGUIADDONS
#include <ksystemclipboard.h>
#endif

ClipboardKeeper::ClipboardKeeper(QObject *parent)
    : QObject(parent)
{
    m_lifetime.setSingleShot(true);
    m_lifetime.setInterval(fallbackLifetimeMs);
    connect(&m_lifetime, &QTimer::timeout, this, &ClipboardKeeper::released);
}

QString ClipboardKeeper::markerFormat()
{
    return QStringLiteral("application/x-perspicio-pshot");
}

bool ClipboardKeeper::copy(const QImage &image)
{
    if (image.isNull())
        return false;
    // Só o PNG fica guardado (bem menor que a imagem aberta); os aplicativos pedem image/png
    return copyPng(Exporter::encodePng(image));
}

bool ClipboardKeeper::copyPng(const QByteArray &png)
{
    if (png.isEmpty())
        return false;
    m_png = png;
    m_token = QByteArray::number(QRandomGenerator::global()->generate64(), 16);

    auto *mime = new QMimeData;
    mime->setData(QStringLiteral("image/png"), m_png);
    mime->setData(markerFormat(), m_token);

#ifdef HAVE_KGUIADDONS
    KSystemClipboard *cb = KSystemClipboard::instance();
    cb->setMimeData(mime, QClipboard::Clipboard);
    connect(cb, &KSystemClipboard::changed, this, [this](QClipboard::Mode mode) {
        if (mode == QClipboard::Clipboard)
            clipboardChanged();
    }, Qt::UniqueConnection);
#else
    QClipboard *cb = QGuiApplication::clipboard();
    cb->setMimeData(mime, QClipboard::Clipboard);
    connect(cb, &QClipboard::dataChanged, this, &ClipboardKeeper::clipboardChanged, Qt::UniqueConnection);
#endif
    return true;
}

bool ClipboardKeeper::stillOwned() const
{
#ifdef HAVE_KGUIADDONS
    const QMimeData *md = KSystemClipboard::instance()->mimeData(QClipboard::Clipboard);
#else
    const QMimeData *md = QGuiApplication::clipboard()->mimeData(QClipboard::Clipboard);
#endif
    // Só a lista de formatos é consultada: ler os dados de si mesmo travaria a espera
    return md && md->formats().contains(markerFormat());
}

void ClipboardKeeper::keepAlive()
{
    m_waiting = true;
#ifndef HAVE_KGUIADDONS
    if (QGuiApplication::platformName().startsWith(QLatin1String("wayland")))
        m_lifetime.start();
#endif
}

void ClipboardKeeper::clipboardChanged()
{
    if (!m_waiting || stillOwned())
        return;
    m_png.clear();
    emit released();
}
