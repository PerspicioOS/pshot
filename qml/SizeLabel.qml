// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import Perspicio.UI

// Dimensões da seleção em pixels reais da captura ("1366 × 768").
// Mesmas medidas da dica de ferramenta proposta (fundo de menu, borda, raio 9, texto 12).
Rectangle {
    id: label
    property alias text: t.text

    width: t.implicitWidth + 20
    height: t.implicitHeight + 12
    radius: Theme.menuItemRadius
    color: Theme.menuBg
    border.color: Theme.border

    Accessible.role: Accessible.StaticText
    Accessible.name: qsTr("Tamanho da seleção: %1 pixels").arg(t.text)

    Text {
        id: t
        anchors.centerIn: parent
        color: Theme.text
        font.pixelSize: Theme.fontCaption
        font.features: { "tnum": 1 }   // algarismos de largura fixa: o rótulo não "dança"
    }
}
