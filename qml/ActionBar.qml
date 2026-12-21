// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import Perspicio.UI
import PShot

// Barra de ações: Copiar, Salvar, Salvar como, Editar, Cancelar.
GlassBar {
    id: bar

    IconButton {
        icon: "copy"
        tip: qsTr("Copiar")
        shortcut: "Ctrl+C"
        onClicked: Session.copy()
    }
    IconButton {
        icon: "save"
        tip: qsTr("Salvar em Imagens/Capturas de tela")
        shortcut: "Ctrl+S"
        onClicked: Session.save()
    }
    IconButton {
        icon: "save-as"
        tip: qsTr("Salvar como…")
        shortcut: "Ctrl+Shift+S"
        onClicked: Session.saveAs()
    }

    Rectangle { width: 1; height: Theme.toolbarButtonSize - 14; anchors.verticalCenter: parent.verticalCenter; color: Theme.border }

    IconButton {
        icon: "edit"
        tip: Session.mode === "edit" ? qsTr("Fechar a edição") : qsTr("Editar")
        checked: Session.mode === "edit"
        onClicked: Session.mode === "edit" ? Session.endEdit() : Session.beginEdit()
    }

    Rectangle { width: 1; height: Theme.toolbarButtonSize - 14; anchors.verticalCenter: parent.verticalCenter; color: Theme.border }

    IconButton {
        icon: "close"
        tip: qsTr("Cancelar")
        shortcut: "Esc"
        onClicked: Session.cancel()
    }
}
