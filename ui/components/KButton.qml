// SPDX-License-Identifier: GPL-3.0-or-later
// Console key with Normal / Hover / Pressed / Active / Disabled / Warning / Error
// states (white paper 5.11). Every key has a text label and a tooltip.
import QtQuick
import QtQuick.Controls
import TildeSwitcher

Item {
    id: root
    property string text
    property string sub
    property string tone: "" // "", pgm, pvw, sel, on, warn, error, cut, auto
    property bool blink: false
    property string tip
    property int fontSize: 15
    property real pulse: 1
    signal clicked()

    implicitHeight: 44
    implicitWidth: Math.max(56, col.implicitWidth + 22)
    activeFocusOnTab: true
    opacity: enabled ? 1 : 0.35
    Accessible.role: Accessible.Button
    Accessible.name: text
    Accessible.description: tip
    Keys.onReturnPressed: clicked()
    Keys.onEnterPressed: clicked()

    readonly property var tones: ({
        pgm: ["#ff5a50", "#d8231a", "#ffffff"], pvw: ["#4cea86", "#1fa954", "#04150a"],
        sel: ["#ffd352", "#e9a800", "#1d1400"], on: ["#5db4ff", "#1f7fe0", "#ffffff"],
        warn: ["#ffd352", "#e9a800", "#1d1400"], error: ["#ff5a50", "#a3150e", "#ffffff"],
        cut: ["#f4f6f9", "#c9ced6", "#111111"], auto: ["#ff5a50", "#c81d14", "#ffffff"] })
    readonly property var tc: tones[tone]

    Rectangle { // glow for lit keys
        visible: !!root.tc && root.tone !== "cut"
        anchors.fill: face
        anchors.margins: -4
        radius: 10
        color: "transparent"
        border.width: 4
        border.color: root.tc ? root.tc[0] : "transparent"
        opacity: 0.28 * face.opacity
    }
    Rectangle {
        id: face
        width: parent.width
        height: parent.height
        y: ma.pressed ? 1 : 0
        radius: 6
        border.color: "#55000000"
        opacity: root.blink ? root.pulse : 1
        gradient: Gradient {
            GradientStop { position: 0; color: root.tc ? root.tc[0] : (ma.containsMouse ? Theme.keyHover1 : Theme.key1) }
            GradientStop { position: 1; color: root.tc ? root.tc[1] : (ma.containsMouse ? Theme.keyHover2 : Theme.key2) }
        }
        Rectangle { // top highlight
            x: 1; y: 1; width: parent.width - 2; height: 1
            color: "#22ffffff"
        }
        Column {
            id: col
            anchors.centerIn: parent
            spacing: 1
            Text {
                id: label
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.text
                font.family: Theme.condensed
                font.weight: Font.DemiBold
                font.pixelSize: root.fontSize
                font.letterSpacing: 0.3
                color: root.tc ? root.tc[2] : (ma.containsMouse ? Theme.hi : Theme.keyText)
            }
            Text {
                visible: root.sub !== ""
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.sub
                font.family: Theme.family
                font.pixelSize: 11
                color: label.color
                opacity: 0.78
            }
        }
    }
    SequentialAnimation on pulse {
        running: root.blink
        loops: Animation.Infinite
        NumberAnimation { to: 0.5; duration: 450 }
        NumberAnimation { to: 1; duration: 450 }
        onRunningChanged: if (!running) root.pulse = 1
    }
    Rectangle { // keyboard focus ring
        visible: root.activeFocus
        anchors.fill: face
        anchors.margins: -3
        radius: 8
        color: "transparent"
        border.color: Theme.blue
        border.width: 2
    }
    MouseArea {
        id: ma
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: root.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: { root.forceActiveFocus(); root.clicked() }
    }
    ToolTip.visible: ma.containsMouse && root.tip !== ""
    ToolTip.text: root.tip
    ToolTip.delay: 700
}
