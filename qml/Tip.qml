// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import QtQuick.Controls.Basic
import Perspicio.UI

// Dica de ferramenta. Cópia fiel da proposta "ProposalToolTip" da Perspicio UI Gallery
// (fundo de menu, borda fina, raio 9, texto 12, aparece após 600 ms). Enquanto a dica não for
// aprovada para a biblioteca, ela fica no PShot; depois, trocar por um componente do módulo.
ToolTip {
    id: tip
    delay: 600
    timeout: 5000
    padding: 0
    leftPadding: 10
    rightPadding: 10
    topPadding: 6
    bottomPadding: 6
    contentItem: Text {
        text: tip.text
        color: Theme.text
        font.pixelSize: Theme.fontCaption
    }
    background: Rectangle {
        radius: Theme.menuItemRadius
        color: Theme.menuBg
        border.color: Theme.border
    }
    enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationFade } }
    exit: Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.durationFade } }
}
