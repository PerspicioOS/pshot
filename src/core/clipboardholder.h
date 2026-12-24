// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once
#include <QByteArray>
#include <QString>
#include <sys/types.h>

class QLockFile;

// Processo de retenção da área de transferência ("pshot --hold-clipboard").
//
// No Linux quem copia é quem entrega a imagem quando outro programa cola. Depois de copiar, a
// interface do PShot fecha e um processo mínimo do próprio pshot (só QtGui, sem janelas, sem
// QML) recebe o PNG pela memória (memfd, nada vai para o disco) e fica com a imagem.
//
// Regras do ciclo de vida (BUG-001 da 0.1.1: um processo novo a cada cópia, sem fim):
//  1. Existe NO MÁXIMO UM processo de retenção por sessão. Quem segura a "vaga" é dono de um
//     QLockFile em $XDG_RUNTIME_DIR/pshot-clipboard.lock.
//  2. Um processo de retenção novo primeiro assume a área de transferência (para ela nunca
//     ficar vazia) e só então encerra o anterior (SIGTERM) e toma a vaga.
//  3. Cada processo encerra sozinho quando perde a posse da área de transferência
//     (ClipboardKeeper::released); a regra 2 é a garantia para quando esse aviso não chega.
namespace ClipboardHolder {

constexpr int kDataFd = 3;     // PNG (memfd) no processo de retenção
constexpr int kStatusFd = 4;   // '1' quando a área de transferência foi assumida

// Abre "<exe> --hold-clipboard" com o PNG e espera a confirmação (até timeoutMs).
// Devolve o PID do processo de retenção, ou 0 se falhou.
pid_t spawn(const QString &exe, const QByteArray &png, int timeoutMs = 5000);

// Lê o PNG do descritor kDataFd (no processo de retenção)
QByteArray readPng();
void reportStatus(bool ok);

// Toma a vaga única: encerra o processo de retenção anterior (se for mesmo um
// "pshot --hold-clipboard" deste executável) e trava o arquivo de vaga. O QLockFile devolvido
// precisa viver enquanto o processo segurar a imagem. Nunca devolve nullptr: se a vaga não
// puder ser travada (pasta sem permissão), segue sem ela.
QLockFile *claimSlot();

QString slotPath();

// Marca este processo como de retenção (nome "pshot-clipboard" em /proc/PID/comm). Só um
// processo marcado e do mesmo executável pode ser encerrado por claimSlot, então uma captura
// aberta nunca é encerrada, nem se o sistema reaproveitar o PID.
void markAsHolder();
constexpr const char *kHolderName = "pshot-clipboard";   // até 15 caracteres (limite do kernel)

// true se o PID é um processo de retenção do PShot do mesmo executável que este processo
bool isHolderProcess(pid_t pid);

}   // namespace ClipboardHolder
