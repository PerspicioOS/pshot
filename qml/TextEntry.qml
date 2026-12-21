// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import Perspicio.UI
import PShot

// Caixa de texto da ferramenta Texto. Enter confirma, Shift+Enter quebra a linha, Esc
// descarta; clicar fora também confirma. A fonte e o tamanho são os mesmos da imagem final.
Item {
    id: entry

    property bool active: false
    signal committed(real x, real y, string text)

    function open(px, py) {
        x = px
        y = py
        input.text = ""
        active = true
        input.forceActiveFocus()
    }
    // Tira o foco da caixa: senão ela continua recebendo Ctrl+Z, Ctrl+C... depois de fechada
    function release() {
        input.focus = false
        if (entry.parent)
            entry.parent.forceActiveFocus()
    }
    function commit() {
        if (!active)
            return
        active = false
        release()
        if (input.text.trim().length > 0)
            committed(x, y, input.text)
        input.text = ""
    }
    function cancel() {
        active = false
        release()
        input.text = ""
    }

    visible: active
    width: Math.max(40, input.contentWidth + 2)
    height: input.contentHeight

    Rectangle {
        anchors.fill: parent
        anchors.margins: -4
        color: "transparent"
        border.width: 1
        border.color: Theme.accent
        radius: 4
    }

    TextEdit {
        id: input
        width: Math.max(40, contentWidth + 2)
        color: Session.color
        font.pixelSize: { Session.thickness; return Math.max(4, Session.sizeFor("text") / Session.scale) }
        selectByMouse: true
        wrapMode: TextEdit.NoWrap
        Accessible.role: Accessible.EditableText
        Accessible.name: qsTr("Texto da anotação")
        Keys.onPressed: event => {
            if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
                    && !(event.modifiers & Qt.ShiftModifier)) {
                entry.commit()
                event.accepted = true
            } else if (event.key === Qt.Key_Escape) {
                entry.cancel()
                event.accepted = true
            }
        }
        onActiveFocusChanged: if (!activeFocus && entry.active) entry.commit()
    }
}
