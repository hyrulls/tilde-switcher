// SPDX-License-Identifier: GPL-3.0-or-later
// Step-by-step guided tour that highlights real parts of the console.
import QtQuick
import QtQuick.Layouts
import TildeSwitcher

Item {
    id: root
    property var steps: [] // [{ item, ms: [title, text], en: [title, text] }]
    property int index: 0
    property var flick // Flickable to scroll the target into view
    visible: false
    anchors.fill: parent
    z: 1000
    readonly property var step: steps.length ? steps[index] : null
    readonly property var copy: step ? (App.language === "en" ? step.en : step.ms) : ["", ""]
    property rect r: Qt.rect(0, 0, 0, 0)

    function start() { index = 0; visible = true; place() }
    function stop() { visible = false }
    function place() {
        if (!step || !step.item) return
        if (flick) {
            var p = step.item.mapToItem(flick.contentItem, 0, 0)
            var target = Math.max(0, Math.min(p.y - 120, flick.contentHeight - flick.height))
            flick.contentY = target
        }
        Qt.callLater(function () { var q = step.item.mapToItem(root, 0, 0); r = Qt.rect(q.x, q.y, step.item.width, step.item.height) })
    }
    onIndexChanged: place()
    onWidthChanged: if (visible) place()

    // Dim everything except the highlighted rectangle.
    Rectangle { x: 0; y: 0; width: parent.width; height: Math.max(0, root.r.y - 6); color: "#aa000000" }
    Rectangle { x: 0; y: root.r.y + root.r.height + 6; width: parent.width; height: Math.max(0, parent.height - y); color: "#aa000000" }
    Rectangle { x: 0; y: root.r.y - 6; width: Math.max(0, root.r.x - 6); height: root.r.height + 12; color: "#aa000000" }
    Rectangle { x: root.r.x + root.r.width + 6; y: root.r.y - 6; width: Math.max(0, parent.width - x); height: root.r.height + 12; color: "#aa000000" }
    Rectangle {
        x: root.r.x - 6; y: root.r.y - 6; width: root.r.width + 12; height: root.r.height + 12
        radius: 12; color: "transparent"; border.color: Theme.yellow; border.width: 3
        Behavior on x { NumberAnimation { duration: 200 } }
        Behavior on y { NumberAnimation { duration: 200 } }
    }
    MouseArea { anchors.fill: parent } // block clicks behind the tour

    Rectangle {
        id: card
        width: Math.min(400, root.width - 24)
        height: cardCol.implicitHeight + 32
        x: Math.max(12, Math.min(root.r.x, root.width - width - 12))
        y: root.r.y + root.r.height + 16 + height < root.height ? root.r.y + root.r.height + 16 : Math.max(12, root.r.y - height - 16)
        radius: 12
        color: Theme.panel
        border.color: Theme.yellow
        ColumnLayout {
            id: cardCol
            x: 16; y: 16; width: parent.width - 32
            spacing: 8
            Text { text: root.copy[0]; color: Theme.hi; font.family: Theme.condensed; font.weight: Font.Bold; font.pixelSize: 21 }
            Text { text: root.copy[1]; color: Theme.ink; font.pixelSize: 15; wrapMode: Text.WordWrap; Layout.fillWidth: true }
            RowLayout {
                Layout.fillWidth: true
                Label2 { text: (root.index + 1) + " / " + root.steps.length; Layout.fillWidth: true }
                KButton { text: I18n.t("Kembali"); enabled: root.index > 0; onClicked: root.index-- }
                KButton { text: I18n.t("Tamat"); onClicked: root.stop() }
                KButton { text: root.index === root.steps.length - 1 ? I18n.t("Selesai") : I18n.t("Seterusnya"); tone: "sel"
                          onClicked: root.index === root.steps.length - 1 ? root.stop() : root.index++ }
            }
        }
    }
    Keys.onEscapePressed: stop()
}
