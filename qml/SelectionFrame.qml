// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import Perspicio.UI

// Moldura da seleção (cor de destaque) com as oito alças de redimensionamento.
// [Novo no PShot — pendente de aprovação visual: alças de 10 px, brancas com borda de destaque]
Item {
    id: frame

    property rect rectangle
    property bool handlesVisible: true
    readonly property int handle: 10

    x: rectangle.x
    y: rectangle.y
    width: rectangle.width
    height: rectangle.height

    Rectangle {
        anchors.fill: parent
        anchors.margins: -Theme.focusRingWidth / 2
        color: "transparent"
        border.width: Theme.focusRingWidth
        border.color: Theme.accent
    }

    Repeater {
        model: frame.handlesVisible ? [[0, 0], [0.5, 0], [1, 0], [0, 0.5], [1, 0.5], [0, 1], [0.5, 1], [1, 1]] : []
        Rectangle {
            required property var modelData
            width: frame.handle
            height: frame.handle
            radius: width / 2
            x: frame.width * modelData[0] - width / 2
            y: frame.height * modelData[1] - height / 2
            color: "white"
            border.width: Theme.focusRingWidth
            border.color: Theme.accent
            // Alças dos lados somem quando a seleção é pequena demais para elas
            visible: (modelData[0] !== 0.5 || frame.width > frame.handle * 4)
                     && (modelData[1] !== 0.5 || frame.height > frame.handle * 4)
        }
    }
}
