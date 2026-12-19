// SPDX-License-Identifier: GPL-3.0-or-later
// Multiview tile with tally (white paper 5.4): red = on air, green = preview.
import QtQuick
import QtQuick.Layouts
import TildeSwitcher

Rectangle {
    id: root
    property string channel
    property string bus
    property string name
    property string tally: "" // pgm | pvw | ""
    property bool lost: false
    property bool available: true
    signal clicked()
    signal doubleClicked()

    color: "#000000"
    radius: 8
    border.width: 2
    border.color: tally === "pgm" ? Theme.red : tally === "pvw" ? Theme.green : Theme.line
    opacity: available ? 1 : 0.35
    implicitHeight: v.height + strip.height + 4
    clip: true
    Accessible.role: Accessible.Button
    Accessible.name: bus + " " + name

    Column {
        anchors.fill: parent
        anchors.margins: 2
        VideoView { id: v; channel: root.channel; width: parent.width; height: width * 9 / 16 }
        Rectangle {
            id: strip
            width: parent.width; height: 24
            color: Theme.monitorBar
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 7; anchors.rightMargin: 5
                spacing: 6
                Text { text: root.bus; color: "#ffffff"; font.family: Theme.condensed; font.weight: Font.Bold; font.pixelSize: 13 }
                Text { text: root.name; color: "#cfd5de"; font.family: Theme.condensed; font.pixelSize: 13; elide: Text.ElideRight; Layout.fillWidth: true }
                Rectangle {
                    visible: tag.text !== ""
                    implicitWidth: tag.implicitWidth + 8; implicitHeight: 16; radius: 3
                    color: !root.available ? "#555555" : root.lost ? "#555555" : root.tally === "pgm" ? Theme.red : Theme.green
                    Text { id: tag; anchors.centerIn: parent; font.family: Theme.condensed; font.weight: Font.Bold; font.pixelSize: 11
                        color: root.tally === "pvw" && !root.lost && root.available ? "#04150a" : "#ffffff"
                        text: !root.available ? "OFF" : root.lost ? "NO SIG" : root.tally === "pgm" ? "PGM" : root.tally === "pvw" ? "PVW" : "" }
                }
            }
        }
    }
    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
        onDoubleClicked: root.doubleClicked()
    }
}
