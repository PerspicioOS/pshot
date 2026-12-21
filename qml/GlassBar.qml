// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import QtQuick.Effects
import Perspicio.UI

// Barra flutuante em pílula, com o "vidro" do Perspicio: a captura congelada atrás dela é
// desfocada pelo próprio PShot e coberta pelo fundo de janela translúcido do tema
// (Theme.windowBg, 74% com desfoque), com a borda fina do tema.
Item {
    id: bar

    property Item backdrop                  // a imagem congelada (mesma janela)
    property bool glass: true
    default property alias content: row.data
    readonly property int padding: (Theme.toastHeight - Theme.toolbarButtonSize) / 2

    implicitWidth: row.implicitWidth + padding * 2
    implicitHeight: Theme.toastHeight
    width: implicitWidth
    height: implicitHeight

    // Pedaço da captura que está atrás da barra
    ShaderEffectSource {
        id: behind
        visible: false
        live: true
        sourceItem: bar.glass ? bar.backdrop : null
        sourceRect: {
            // Dependências para recalcular quando a barra se move
            bar.x; bar.y; bar.width; bar.height
            if (bar.parent) { bar.parent.x; bar.parent.y }
            if (!bar.backdrop)
                return Qt.rect(0, 0, 0, 0)
            const p = bar.mapToItem(bar.backdrop, 0, 0)
            return Qt.rect(p.x, p.y, bar.width, bar.height)
        }
    }

    Rectangle {
        id: mask
        anchors.fill: parent
        radius: height / 2
        visible: false
        layer.enabled: true
    }

    MultiEffect {
        anchors.fill: parent
        visible: bar.glass && bar.backdrop !== null
        source: behind
        autoPaddingEnabled: false
        blurEnabled: true
        blur: 1.0
        blurMax: 48
        saturation: 0.15
        maskEnabled: true
        maskSource: mask
    }

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: Theme.windowBg
        border.color: Theme.border
    }

    Row {
        id: row
        anchors.centerIn: parent
        spacing: Theme.toolbarSpacing
    }
}
