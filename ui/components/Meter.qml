// SPDX-License-Identifier: GPL-3.0-or-later
// Vertical audio meter, −60…0 dBFS, with peak hold.
import QtQuick
import TildeSwitcher

Rectangle {
    id: root
    property real levelDb: -90
    property real peakDb: -90
    property bool dim: false
    implicitWidth: 12
    implicitHeight: 160
    radius: 3
    color: Theme.input
    border.color: Theme.line
    clip: true
    function frac(db) { return Math.max(0, Math.min(1, (db + 60) / 60)) }
    Item {
        anchors.fill: parent
        anchors.margins: 1
        opacity: root.dim ? 0.3 : 1
        Item {
            id: fillArea
            anchors.bottom: parent.bottom
            width: parent.width
            height: parent.height * root.frac(root.levelDb)
            clip: true
            Column {
                anchors.bottom: parent.bottom
                width: fillArea.width
                Rectangle { width: parent.width; height: (root.height - 2) * 0.12; color: Theme.red }
                Rectangle { width: parent.width; height: (root.height - 2) * 0.18; color: Theme.yellow }
                Rectangle { width: parent.width; height: (root.height - 2) * 0.70; color: Theme.green }
            }
        }
        Rectangle {
            width: parent.width; height: 2
            color: Theme.hi
            y: parent.height * (1 - root.frac(root.peakDb)) - 1
            visible: root.peakDb > -60
        }
    }
}
