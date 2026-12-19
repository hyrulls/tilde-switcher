// SPDX-License-Identifier: GPL-3.0-or-later
// Preview / Program monitor (white paper 5.3).
import QtQuick
import QtQuick.Layouts
import TildeSwitcher

Rectangle {
    id: root
    property string channel: "program"
    property string label: "PROGRAM"
    property color accent: Theme.red
    property string sourceName
    property string status
    property color statusColor: accent
    property string footer
    property string footerRight
    property real progress: 0
    color: "#000000"
    radius: 12
    border.width: 2
    border.color: Qt.rgba(accent.r, accent.g, accent.b, 0.6)
    clip: true
    implicitHeight: head.height + video.height + bar.height + foot.height + 4

    Column {
        anchors.fill: parent
        anchors.margins: 2
        Rectangle {
            id: head
            width: parent.width; height: 34
            color: Theme.monitorBar
            radius: 10
            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 10; color: parent.color }
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12
                spacing: 10
                Text { text: root.label; color: root.accent; font.family: Theme.condensed; font.weight: Font.Bold; font.pixelSize: 18; font.letterSpacing: 1 }
                Text { text: root.sourceName; color: "#ffffff"; font.family: Theme.condensed; font.weight: Font.DemiBold; font.pixelSize: 15; elide: Text.ElideRight; Layout.fillWidth: true }
                Text { text: root.status; color: root.statusColor; font.family: Theme.condensed; font.weight: Font.Bold; font.pixelSize: 14; font.letterSpacing: 1 }
            }
        }
        VideoView {
            id: video
            channel: root.channel
            width: parent.width
            height: width * 9 / 16
        }
        Rectangle {
            id: bar
            width: parent.width; height: root.channel === "program" ? 4 : 0
            color: "#1b1f26"
            Rectangle { width: parent.width * root.progress; height: parent.height; color: Theme.yellow }
        }
        Rectangle {
            id: foot
            width: parent.width; height: 28
            color: Theme.monitorBar
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12
                Text { text: root.footer; color: "#9aa3af"; font.family: Theme.condensed; font.pixelSize: 13; font.weight: Font.DemiBold }
                Item { Layout.fillWidth: true }
                Text { text: root.footerRight; color: "#9aa3af"; font.family: Theme.condensed; font.pixelSize: 13; elide: Text.ElideLeft; Layout.maximumWidth: root.width * 0.6 }
            }
        }
    }
}
