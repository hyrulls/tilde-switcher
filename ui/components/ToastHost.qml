// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import TildeSwitcher

Column {
    id: root
    spacing: 8
    width: 380
    z: 900
    ListModel { id: items }
    function show(text, kind) {
        if (!text) return
        items.append({ t: text, k: kind })
        if (items.count > 4) items.remove(0)
        timer.restart()
    }
    Timer { id: timer; interval: 4200; repeat: true; onTriggered: { if (items.count) items.remove(0); if (!items.count) stop() } }
    Repeater {
        model: items
        Rectangle {
            width: root.width
            height: tx.implicitHeight + 22
            radius: 8
            color: Theme.panel2
            border.color: Theme.line
            Rectangle { width: 4; height: parent.height; radius: 2; color: k === "e" ? Theme.red : k === "w" ? Theme.yellow : k === "s" ? Theme.green : Theme.blue }
            Text { id: tx; x: 14; y: 11; width: parent.width - 24; text: t; color: Theme.ink; font.pixelSize: 14; wrapMode: Text.WordWrap }
        }
    }
}
