// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import Perspicio.UI
import PShot

// Ferramentas de edição: recorte, desenho, formas, texto, marca-texto, pixelização,
// ocultação, cor/espessura, desfazer e refazer.
GlassBar {
    id: bar

    Repeater {
        model: [
            { tool: "crop",      icon: "crop",      tip: qsTr("Recortar (ajustar a seleção)") },
            { tool: "pen",       icon: "pen",       tip: qsTr("Desenho livre") },
            { tool: "arrow",     icon: "arrow",     tip: qsTr("Seta") },
            { tool: "rect",      icon: "rect",      tip: qsTr("Retângulo") },
            { tool: "ellipse",   icon: "ellipse",   tip: qsTr("Elipse") },
            { tool: "text",      icon: "text",      tip: qsTr("Texto") },
            { tool: "highlight", icon: "highlight", tip: qsTr("Marca-texto") },
            { tool: "pixelate",  icon: "pixelate",  tip: qsTr("Pixelizar") },
            { tool: "redact",    icon: "redact",    tip: qsTr("Ocultar (tarja preta opaca)") }
        ]
        IconButton {
            required property var modelData
            icon: modelData.icon
            tip: modelData.tip
            checked: Session.tool === modelData.tool
            onClicked: Session.tool = modelData.tool
        }
    }

    Rectangle { width: 1; height: Theme.toolbarButtonSize - 14; anchors.verticalCenter: parent.verticalCenter; color: Theme.border }

    // Cor e espessura atuais; abre a escolha
    Rectangle {
        id: styleButton
        width: Theme.toolbarButtonSize
        height: Theme.toolbarButtonSize
        radius: Theme.itemRadius
        color: popup.opened ? Theme.selected : (styleHover.hovered ? Theme.hover : "transparent")
        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Cor e espessura")
        Keys.onPressed: event => {
            if (event.key === Qt.Key_Space || event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                popup.open()
                event.accepted = true
            }
        }

        Rectangle {
            anchors.centerIn: parent
            width: 8 + Session.thickness * 4
            height: width
            radius: width / 2
            color: Session.color
            border.color: Theme.border
        }
        HoverHandler { id: styleHover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: popup.opened ? popup.close() : popup.open() }
        FocusRing { shown: styleButton.activeFocus; radius: styleButton.radius + 3 }
        Tip { visible: styleHover.hovered && !popup.opened; text: qsTr("Cor e espessura") }

        StylePopup {
            id: popup
            x: (parent.width - width) / 2
            y: -height - 14
        }
    }

    Rectangle { width: 1; height: Theme.toolbarButtonSize - 14; anchors.verticalCenter: parent.verticalCenter; color: Theme.border }

    IconButton {
        icon: "undo"
        tip: qsTr("Desfazer")
        shortcut: "Ctrl+Z"
        enabled: Session.canUndo
        onClicked: Session.undo()
    }
    IconButton {
        icon: "redo"
        tip: qsTr("Refazer")
        shortcut: "Ctrl+Shift+Z"
        enabled: Session.canRedo
        onClicked: Session.redo()
    }
}
