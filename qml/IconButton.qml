// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import QtQuick.Window
import Perspicio.UI

// Botão de barra com ícone desenhado (SVG). Mesmas medidas, cores e comportamento do
// ToolbarButton da Perspicio UI (34 px, raio 10, hover, pressionado, foco pelo teclado);
// a diferença é o ícone em vez de um caractere, o estado "marcado" das ferramentas e a dica.
Rectangle {
    id: btn

    property string icon
    property string tip
    property string shortcut
    property bool checked: false
    signal clicked()

    implicitWidth: Theme.toolbarButtonSize
    implicitHeight: Theme.toolbarButtonSize
    radius: Theme.itemRadius
    opacity: enabled ? 1.0 : Theme.opacityDisabledButton
    color: (checked || tap.pressed) ? Theme.selected
                                    : (hover.hovered ? Theme.hover : "transparent")

    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: tip
    Accessible.checkable: checked
    Accessible.onPressAction: if (enabled) clicked()
    Keys.onPressed: event => {
        if (event.key === Qt.Key_Space || event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
            if (btn.enabled) btn.clicked()
            event.accepted = true
        }
    }

    Image {
        anchors.centerIn: parent
        width: Theme.fontGlyph
        height: Theme.fontGlyph
        sourceSize: Qt.size(Math.ceil(width * Screen.devicePixelRatio), Math.ceil(height * Screen.devicePixelRatio))
        source: btn.icon ? "image://pshot/" + btn.icon + "/" + Theme.text : ""
        smooth: true
    }

    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    TapHandler { id: tap; onTapped: if (btn.enabled) btn.clicked() }
    FocusRing { shown: btn.activeFocus; radius: btn.radius + 3 }

    Tip {
        visible: hover.hovered && btn.tip.length > 0
        text: btn.shortcut ? btn.tip + "  (" + btn.shortcut + ")" : btn.tip
    }
}
