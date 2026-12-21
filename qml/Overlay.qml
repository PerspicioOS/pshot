// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
import QtQuick
import QtQuick.Window
import Perspicio.UI
import PShot

// Sobreposição de um monitor: a captura congelada, a área de fora escurecida, a moldura da
// seleção e, no monitor principal da seleção, as barras flutuantes.
Window {
    id: win

    required property var screenInfo
    property bool showBars: false

    // Desfoque feito pelo próprio PShot sobre a captura congelada (não depende do KWin).
    // No renderizador por software do Qt Quick não há efeitos: as barras ficam mais opacas.
    readonly property bool glass: shot.GraphicsInfo.api !== GraphicsInfo.Software
                                  && shot.GraphicsInfo.api !== GraphicsInfo.Unknown

    screen: screenInfo
    x: screenInfo.virtualX
    y: screenInfo.virtualY
    width: screenInfo.width
    height: screenInfo.height
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
    visibility: Window.FullScreen
    visible: true
    color: "black"
    title: qsTr("PShot")

    onGlassChanged: if (glass) Theme.blur = true
    Component.onCompleted: {
        if (glass)
            Theme.blur = true
        if (showBars)
            requestActivate()
    }

    // ---------- Conversão de coordenadas (janela ↔ pixels da imagem) ----------
    readonly property real sc: Session.scale
    readonly property real ox: screenInfo.virtualX - Session.workspaceX
    readonly property real oy: screenInfo.virtualY - Session.workspaceY
    function toImage(x, y) { return Qt.point((x + ox) * sc, (y + oy) * sc) }
    function toLocalX(ix) { return ix / sc - ox }
    function toLocalY(iy) { return iy / sc - oy }

    // Seleção nas coordenadas desta janela
    readonly property rect sel: Qt.rect(toLocalX(Session.selection.x), toLocalY(Session.selection.y),
                                        Session.selection.width / sc, Session.selection.height / sc)
    readonly property bool editing: Session.mode === "edit"
    readonly property bool cropping: !editing || Session.tool === "crop"

    Connections {
        target: Session
        function onHideRequested() { win.visible = false }
        function onShowRequested() {
            win.visible = true
            win.visibility = Window.FullScreen
            if (win.showBars)
                win.requestActivate()
        }
        function onErrorOccurred(message) { if (win.showBars) toast.show(message) }
    }

    // ---------- Captura congelada (já com as alterações) ----------
    Image {
        id: shot
        anchors.fill: parent
        source: Session.ready ? "image://shot/" + Session.revision : ""
        sourceClipRect: Qt.rect(win.ox * win.sc, win.oy * win.sc, win.width * win.sc, win.height * win.sc)
        cache: false
        asynchronous: false
        smooth: true
        fillMode: Image.Stretch
    }

    // ---------- Área de fora escurecida ----------
    Item {
        anchors.fill: parent
        Rectangle { color: Theme.scrim; x: 0; y: 0; width: parent.width; height: Math.max(0, win.sel.y) }
        Rectangle {
            color: Theme.scrim
            x: 0; y: win.sel.y + win.sel.height
            width: parent.width; height: Math.max(0, parent.height - y)
        }
        Rectangle {
            color: Theme.scrim
            x: 0; y: Math.max(0, win.sel.y)
            width: Math.max(0, win.sel.x)
            height: Math.max(0, Math.min(parent.height, win.sel.y + win.sel.height) - y)
        }
        Rectangle {
            color: Theme.scrim
            x: win.sel.x + win.sel.width; y: Math.max(0, win.sel.y)
            width: Math.max(0, parent.width - x)
            height: Math.max(0, Math.min(parent.height, win.sel.y + win.sel.height) - y)
        }
    }

    // ---------- Prévia do que está sendo desenhado ----------
    LiveLayer {
        id: live
        anchors.fill: parent
        tool: Session.tool
        color: Session.color
        size: { Session.thickness; return Session.sizeFor(Session.tool) / win.sc }   // recalcula ao mudar a espessura
    }

    SelectionFrame {
        id: frame
        rectangle: win.sel
        handlesVisible: win.cropping
    }

    // ---------- Mouse: seleção e desenho ----------
    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton
        cursorShape: Qt.CrossCursor

        property string drag: ""          // "", "new", "move", "l", "r", "t", "b", "tl", "tr", "bl", "br", "draw"
        property point pressLocal
        property point pressImage
        property rect startSel
        property bool moved: false

        function hit(x, y) {
            const r = win.sel
            const m = 8
            const inX = x >= r.x - m && x <= r.x + r.width + m
            const inY = y >= r.y - m && y <= r.y + r.height + m
            if (!inX || !inY)
                return ""
            const l = Math.abs(x - r.x) <= m
            const rr = Math.abs(x - (r.x + r.width)) <= m
            const t = Math.abs(y - r.y) <= m
            const b = Math.abs(y - (r.y + r.height)) <= m
            if (t && l) return "tl"
            if (t && rr) return "tr"
            if (b && l) return "bl"
            if (b && rr) return "br"
            if (l) return "l"
            if (rr) return "r"
            if (t) return "t"
            if (b) return "b"
            return (x > r.x && x < r.x + r.width && y > r.y && y < r.y + r.height) ? "move" : ""
        }

        function cursorFor(h) {
            switch (h) {
            case "tl": case "br": return Qt.SizeFDiagCursor
            case "tr": case "bl": return Qt.SizeBDiagCursor
            case "l": case "r": return Qt.SizeHorCursor
            case "t": case "b": return Qt.SizeVerCursor
            case "move": return Session.fullSelection ? Qt.CrossCursor : Qt.SizeAllCursor
            }
            return Qt.CrossCursor
        }

        onPressed: mouse => {
            if (textEntry.active)
                textEntry.commit()
            win.requestActivate()
            pressLocal = Qt.point(mouse.x, mouse.y)
            pressImage = win.toImage(mouse.x, mouse.y)
            startSel = Session.selection
            moved = false
            if (win.cropping) {
                const h = hit(mouse.x, mouse.y)
                drag = (h === "" || (h === "move" && Session.fullSelection)) ? "new" : h
                return
            }
            if (Session.tool === "text") {
                drag = ""
                textEntry.open(mouse.x, mouse.y)
                return
            }
            drag = "draw"
            live.points = (Session.tool === "pen" || Session.tool === "highlight")
                          ? [Qt.point(mouse.x, mouse.y)]
                          : [Qt.point(mouse.x, mouse.y), Qt.point(mouse.x, mouse.y)]
        }

        onPositionChanged: mouse => {
            if (!pressed) {
                cursorShape = win.cropping ? cursorFor(hit(mouse.x, mouse.y))
                                           : (Session.tool === "text" ? Qt.IBeamCursor : Qt.CrossCursor)
                return
            }
            if (!moved && Math.abs(mouse.x - pressLocal.x) < 3 && Math.abs(mouse.y - pressLocal.y) < 3)
                return
            moved = true
            const p = win.toImage(mouse.x, mouse.y)
            const W = Session.imageWidth, H = Session.imageHeight
            const s = startSel
            if (drag === "draw") {
                if (Session.tool === "pen" || Session.tool === "highlight")
                    live.append(mouse.x, mouse.y)
                else
                    live.points = [pressLocal, Qt.point(mouse.x, mouse.y)]
            } else if (drag === "new") {
                const x1 = Math.max(0, Math.min(W, p.x)), y1 = Math.max(0, Math.min(H, p.y))
                const x0 = Math.max(0, Math.min(W, pressImage.x)), y0 = Math.max(0, Math.min(H, pressImage.y))
                Session.selection = Qt.rect(Math.min(x0, x1), Math.min(y0, y1),
                                            Math.abs(x1 - x0), Math.abs(y1 - y0))
            } else if (drag === "move") {
                const nx = Math.max(0, Math.min(W - s.width, s.x + p.x - pressImage.x))
                const ny = Math.max(0, Math.min(H - s.height, s.y + p.y - pressImage.y))
                Session.selection = Qt.rect(nx, ny, s.width, s.height)
            } else if (drag !== "") {
                let l = s.x, t = s.y, r = s.x + s.width, b = s.y + s.height
                const cx = Math.max(0, Math.min(W, p.x)), cy = Math.max(0, Math.min(H, p.y))
                if (drag.indexOf("l") >= 0) l = cx
                if (drag.indexOf("r") >= 0) r = cx
                if (drag.indexOf("t") >= 0) t = cy
                if (drag.indexOf("b") >= 0) b = cy
                Session.selection = Qt.rect(Math.min(l, r), Math.min(t, b), Math.abs(r - l), Math.abs(b - t))
            }
        }

        onReleased: mouse => {
            if (drag === "draw") {
                const pts = []
                for (let i = 0; i < live.points.length; ++i)
                    pts.push(win.toImage(live.points[i].x, live.points[i].y))
                if (moved || Session.tool === "pen" || Session.tool === "highlight")
                    Session.addShape(Session.tool, pts)
                live.clear()
            } else if (drag === "new" && (!moved || Session.selection.width < 3 || Session.selection.height < 3)) {
                // Um clique (ou um arrasto mínimo) não desfaz a seleção que já existia
                Session.selection = startSel
            }
            drag = ""
        }
    }

    TextEntry {
        id: textEntry
        onCommitted: (x, y, text) => {
            const p = win.toImage(x, y)
            Session.addText(p.x, p.y, text)
        }
    }

    SizeLabel {
        id: sizeLabel
        // Mostrada no monitor onde está o canto superior esquerdo da seleção
        visible: win.sel.x >= -1 && win.sel.x < win.width && win.sel.y >= -1 && win.sel.y < win.height
        text: Math.round(Session.selection.width) + " × " + Math.round(Session.selection.height)
        x: Math.max(8, Math.min(win.width - width - 8, win.sel.x))
        y: win.sel.y - height - 8 >= 8 ? win.sel.y - height - 8 : win.sel.y + 8
    }

    // ---------- Barras flutuantes ----------
    Column {
        id: bars
        visible: win.showBars
        spacing: 8
        opacity: area.pressed ? 0 : 1
        Behavior on opacity { NumberAnimation { duration: Theme.durationFade } }

        readonly property real margin: 16
        // Abaixo da seleção; se não couber, dentro dela, junto à borda de baixo; se a seleção
        // for baixa demais, acima dela.
        x: Math.max(margin, Math.min(win.width - width - margin, win.sel.x + (win.sel.width - width) / 2))
        y: {
            const below = win.sel.y + win.sel.height + margin
            if (below + height + margin <= win.height)
                return below
            const inside = win.sel.y + win.sel.height - height - margin * 1.5
            if (inside >= win.sel.y + margin)
                return Math.min(inside, win.height - height - margin)
            return Math.max(margin, win.sel.y - height - margin)
        }

        EditBar {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: win.editing
            backdrop: shot
            glass: win.glass
        }
        ActionBar {
            anchors.horizontalCenter: parent.horizontalCenter
            backdrop: shot
            glass: win.glass
        }
    }

    Toast {
        id: toast
        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.max(16, bars.y - height - 12)
    }

    // ---------- Atalhos ----------
    Shortcut { sequences: ["Ctrl+C"]; enabled: !textEntry.active; onActivated: Session.copy() }
    Shortcut { sequences: ["Return", "Enter"]; enabled: !textEntry.active; onActivated: Session.copy() }
    Shortcut { sequences: ["Ctrl+S"]; enabled: !textEntry.active; onActivated: Session.save() }
    Shortcut { sequences: ["Ctrl+Shift+S"]; enabled: !textEntry.active; onActivated: Session.saveAs() }
    Shortcut { sequences: ["Ctrl+Z"]; enabled: !textEntry.active; onActivated: Session.undo() }
    Shortcut { sequences: ["Ctrl+Shift+Z", "Ctrl+Y"]; enabled: !textEntry.active; onActivated: Session.redo() }
    Shortcut {
        sequences: ["Escape"]
        onActivated: textEntry.active ? textEntry.cancel() : Session.cancel()
    }
    // Setas movem a seleção (Shift: 10 px); Alt+setas mudam o tamanho
    Shortcut { sequences: ["Left"]; enabled: !textEntry.active; onActivated: win.nudge(-1, 0, false) }
    Shortcut { sequences: ["Right"]; enabled: !textEntry.active; onActivated: win.nudge(1, 0, false) }
    Shortcut { sequences: ["Up"]; enabled: !textEntry.active; onActivated: win.nudge(0, -1, false) }
    Shortcut { sequences: ["Down"]; enabled: !textEntry.active; onActivated: win.nudge(0, 1, false) }
    Shortcut { sequences: ["Shift+Left"]; enabled: !textEntry.active; onActivated: win.nudge(-10, 0, false) }
    Shortcut { sequences: ["Shift+Right"]; enabled: !textEntry.active; onActivated: win.nudge(10, 0, false) }
    Shortcut { sequences: ["Shift+Up"]; enabled: !textEntry.active; onActivated: win.nudge(0, -10, false) }
    Shortcut { sequences: ["Shift+Down"]; enabled: !textEntry.active; onActivated: win.nudge(0, 10, false) }
    Shortcut { sequences: ["Alt+Left"]; enabled: !textEntry.active; onActivated: win.nudge(-1, 0, true) }
    Shortcut { sequences: ["Alt+Right"]; enabled: !textEntry.active; onActivated: win.nudge(1, 0, true) }
    Shortcut { sequences: ["Alt+Up"]; enabled: !textEntry.active; onActivated: win.nudge(0, -1, true) }
    Shortcut { sequences: ["Alt+Down"]; enabled: !textEntry.active; onActivated: win.nudge(0, 1, true) }

    function nudge(dx, dy, resize) {
        const s = Session.selection
        const W = Session.imageWidth, H = Session.imageHeight
        const px = dx * sc, py = dy * sc
        if (resize)
            Session.selection = Qt.rect(s.x, s.y, Math.max(1, Math.min(W - s.x, s.width + px)),
                                        Math.max(1, Math.min(H - s.y, s.height + py)))
        else
            Session.selection = Qt.rect(Math.max(0, Math.min(W - s.width, s.x + px)),
                                        Math.max(0, Math.min(H - s.height, s.y + py)), s.width, s.height)
    }
}
