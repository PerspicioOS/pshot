// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once
#include <QByteArray>
#include <QDateTime>
#include <QImage>
#include <QString>
#include <QStringList>

// Gravação das capturas: PNG (padrão), JPEG e WebP.
namespace Exporter {

// Formatos que o sistema consegue gravar, na ordem PNG, JPEG, WebP ("png", "jpg", "webp").
// WebP depende do plugin de imagens do Qt (pacote qt6-image-formats-plugins).
QStringList availableFormats();
bool isAvailable(const QString &format);

// "png", "jpg" ou "webp" a partir da extensão; vazio se não for nenhum deles
QString formatForPath(const QString &path);
QString extensionFor(const QString &format);

// Filtros do diálogo "Salvar como" e o formato de cada um
QStringList dialogFilters();
QString formatForFilter(const QString &filter);

// "Captura de tela 2026-12-20 20-35-12.png" na pasta; acrescenta " (2)", " (3)"... se já existir
QString uniqueFileName(const QString &directory, const QString &format, const QDateTime &when);

// Grava com segurança (arquivo temporário + troca no fim). quality vale para JPEG e WebP.
bool write(const QImage &image, const QString &path, const QString &format, int quality,
           QString *error = nullptr);

// PNG em memória, para a área de transferência
QByteArray encodePng(const QImage &image);

}   // namespace Exporter
