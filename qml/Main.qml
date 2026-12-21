// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import QtQuick.Window
import Perspicio.UI
import PShot

// Uma janela de sobreposição por monitor. Todas mostram a mesma captura congelada e a mesma
// seleção (guardada na Session); as barras aparecem só no monitor com a maior parte da seleção.
QtObject {
    id: app

    // Monitor que mostra as barras: o que contém a maior parte da seleção
    readonly property int barsScreen: {
        const sel = Session.selection
        const sc = Session.scale
        const sx = sel.x / sc + Session.workspaceX
        const sy = sel.y / sc + Session.workspaceY
        const sw = sel.width / sc
        const sh = sel.height / sc
        const screens = Qt.application.screens
        let best = 0, bestArea = -1
        for (let i = 0; i < screens.length; ++i) {
            const s = screens[i]
            const w = Math.min(sx + sw, s.virtualX + s.width) - Math.max(sx, s.virtualX)
            const h = Math.min(sy + sh, s.virtualY + s.height) - Math.max(sy, s.virtualY)
            const area = w > 0 && h > 0 ? w * h : 0
            if (area > bestArea) { best = i; bestArea = area }
        }
        return best
    }

    property Instantiator overlays: Instantiator {
        model: Qt.application.screens
        delegate: Overlay {
            required property var modelData
            required property int index
            screenInfo: modelData
            showBars: index === app.barsScreen
        }
    }
}
