// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import QtQuick.Controls.Basic
import Perspicio.UI
import PShot

// Escolha de cor (8 cores) e espessura (fina, média, grossa).
// Painel flutuante com o mesmo fundo, borda e raio dos menus da Perspicio UI.
// [Novo no PShot — pendente de aprovação visual: as 8 cores e os 3 níveis de espessura]
Popup {
    id: popup

    readonly property var colors: [
        { c: "#E5484D", n: qsTr("Vermelho") },
        { c: "#F76B15", n: qsTr("Laranja") },
        { c: "#FFD60A", n: qsTr("Amarelo") },
        { c: "#30A46C", n: qsTr("Verde") },
        { c: "#12A594", n: qsTr("Verde-petróleo") },
        { c: "#3E63DD", n: qsTr("Azul") },
        { c: "#1C1D21", n: qsTr("Preto") },
        { c: "#FFFFFF", n: qsTr("Branco") }
    ]

    padding: Theme.menuPadding + 4
    // Modal (sem escurecer): o clique fora só fecha a escolha, não desenha na captura
    modal: true
    dim: false
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    background: Rectangle {
        radius: Theme.menuRadius
        color: Theme.menuBg
        border.color: Theme.border
    }

    enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationFade } }
    exit: Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.durationFade } }

    contentItem: Column {
        spacing: 10

        Grid {
            columns: 4
            spacing: 6
            Repeater {
                model: popup.colors
                Rectangle {
                    id: swatch
                    required property var modelData
                    readonly property bool current: Qt.colorEqual(Session.color, modelData.c)
                    width: 30; height: 30
                    radius: Theme.itemRadius
                    color: current ? Theme.selected : (h.hovered ? Theme.hover : "transparent")
                    activeFocusOnTab: true
                    Accessible.role: Accessible.RadioButton
                    Accessible.name: modelData.n
                    Accessible.checked: current
                    Keys.onSpacePressed: Session.color = modelData.c
                    Rectangle {
                        anchors.centerIn: parent
                        width: 18; height: 18; radius: 9
                        color: swatch.modelData.c
                        border.color: Theme.border
                    }
                    HoverHandler { id: h; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: Session.color = swatch.modelData.c }
                    FocusRing { shown: swatch.activeFocus; radius: swatch.radius + 3 }
                    Tip { visible: h.hovered; text: swatch.modelData.n }
                }
            }
        }

        Rectangle { width: parent.width; height: 1; color: Theme.border }

        Row {
            spacing: 6
            anchors.horizontalCenter: parent.horizontalCenter
            Repeater {
                model: [qsTr("Fina"), qsTr("Média"), qsTr("Grossa")]
                Rectangle {
                    id: level
                    required property string modelData
                    required property int index
                    readonly property bool current: Session.thickness === index
                    width: 40; height: 30
                    radius: Theme.itemRadius
                    color: current ? Theme.selected : (lh.hovered ? Theme.hover : "transparent")
                    activeFocusOnTab: true
                    Accessible.role: Accessible.RadioButton
                    Accessible.name: qsTr("Espessura %1").arg(modelData)
                    Accessible.checked: current
                    Keys.onSpacePressed: Session.thickness = index
                    Rectangle {
                        anchors.centerIn: parent
                        width: 22
                        height: [2, 4, 7][level.index]
                        radius: height / 2
                        color: Theme.text
                    }
                    HoverHandler { id: lh; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: Session.thickness = level.index }
                    FocusRing { shown: level.activeFocus; radius: level.radius + 3 }
                    Tip { visible: lh.hovered; text: level.modelData }
                }
            }
        }
    }
}
