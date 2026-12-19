// SPDX-License-Identifier: GPL-3.0-or-later
// Themed slider; vertical sliders are used for faders and the T-bar.
import QtQuick
import QtQuick.Controls
import TildeSwitcher

Slider {
    id: root
    property color accent: Theme.yellow
    property bool big: false
    // Engine value to follow. Using a Binding (not `value:`) keeps the slider in
    // sync with the engine even after the operator has dragged it.
    property real bound: 0
    Binding on value { value: root.bound; when: !root.pressed; restoreMode: Binding.RestoreNone }
    implicitHeight: orientation === Qt.Vertical ? 160 : 32
    implicitWidth: orientation === Qt.Vertical ? (big ? 48 : 30) : 160
    background: Rectangle {
        x: root.orientation === Qt.Vertical ? (root.width - width) / 2 : root.leftPadding
        y: root.orientation === Qt.Vertical ? root.topPadding : (root.height - height) / 2
        width: root.orientation === Qt.Vertical ? (root.big ? 10 : 6) : root.availableWidth
        height: root.orientation === Qt.Vertical ? root.availableHeight : 6
        radius: 3
        color: Theme.input
        border.color: Theme.line
        Rectangle {
            visible: root.orientation === Qt.Horizontal
            width: root.visualPosition * parent.width
            height: parent.height
            radius: 3
            color: root.accent
        }
    }
    handle: Rectangle {
        x: root.orientation === Qt.Vertical ? (root.width - width) / 2 : root.leftPadding + root.visualPosition * (root.availableWidth - width)
        y: root.orientation === Qt.Vertical ? root.topPadding + root.visualPosition * (root.availableHeight - height) : (root.height - height) / 2
        width: root.orientation === Qt.Vertical ? (root.big ? 44 : 26) : 20
        height: root.orientation === Qt.Vertical ? (root.big ? 22 : 14) : 20
        radius: root.orientation === Qt.Vertical ? 4 : 10
        color: root.pressed ? Qt.lighter(root.accent, 1.2) : root.accent
        border.color: "#55000000"
        Rectangle {
            visible: root.orientation === Qt.Vertical
            anchors.centerIn: parent
            width: parent.width - 8; height: 2
            color: "#66000000"
        }
    }
}
