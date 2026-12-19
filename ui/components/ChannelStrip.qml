// SPDX-License-Identifier: GPL-3.0-or-later
// One mixer channel strip (white paper 5.7).
import QtQuick
import QtQuick.Layouts
import TildeSwitcher

Rectangle {
    id: root
    property int ch
    property string name
    property string desc
    property string mode
    property real faderDb
    property real levelDb
    property real peakDb
    property bool clip
    property bool mute
    property bool solo
    property bool eqActive
    property bool compOn
    property bool gateOn
    property bool canAfv
    property bool dimmed
    signal openSettings()

    implicitWidth: 100
    implicitHeight: col.implicitHeight + 16
    radius: 10
    color: Theme.panel2
    border.color: Theme.line

    function dbText(db) { return db <= -59.5 ? "-∞" : (db > 0 ? "+" : "") + db.toFixed(1) + " dB" }

    ColumnLayout {
        id: col
        anchors.fill: parent
        anchors.margins: 8
        spacing: 6
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 42
            radius: 6
            color: Theme.input
            border.color: Theme.line
            Column {
                anchors.centerIn: parent
                Text { anchors.horizontalCenter: parent.horizontalCenter; text: (root.ch + 1) + " · " + root.name; color: Theme.hi; font.family: Theme.condensed; font.weight: Font.Bold; font.pixelSize: 14 }
                Text { anchors.horizontalCenter: parent.horizontalCenter; text: I18n.t(root.desc); color: Theme.muted; font.family: Theme.condensed; font.pixelSize: 12; width: root.width - 20; horizontalAlignment: Text.AlignHCenter; elide: Text.ElideRight }
            }
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.openSettings() }
        }
        KButton {
            Layout.fillWidth: true
            implicitHeight: 34
            fontSize: 13
            text: root.mode.toUpperCase()
            tone: root.mode === "on" ? "pvw" : root.mode === "afv" ? "sel" : ""
            tip: I18n.t("ON: sentiasa aktif · AFV: ikut video Program · OFF")
            onClicked: App.audio.cycleMode(root.ch)
        }
        Rectangle { Layout.fillWidth: true; implicitHeight: 5; radius: 2; color: root.clip ? Theme.red : "#3a1210" }
        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 8
            Meter { levelDb: root.levelDb; peakDb: root.peakDb; dim: root.dimmed; implicitHeight: 170 }
            VSlider {
                orientation: Qt.Vertical
                implicitHeight: 176
                from: -60; to: 10; stepSize: 0.5
                bound: root.faderDb
                onMoved: App.audio.setParam(root.ch, "faderDb", value)
                Accessible.name: I18n.t("Fader saluran") + " " + (root.ch + 1)
            }
        }
        Text { Layout.alignment: Qt.AlignHCenter; text: root.dbText(root.faderDb); color: Theme.muted; font.family: Theme.condensed; font.weight: Font.DemiBold; font.pixelSize: 13 }
        Row {
            Layout.alignment: Qt.AlignHCenter
            spacing: 3
            Repeater {
                model: [["EQ", root.eqActive], ["CMP", root.compOn], ["GT", root.gateOn]]
                Rectangle {
                    implicitWidth: t.implicitWidth + 8; implicitHeight: 17; radius: 3
                    color: modelData[1] ? Theme.green : Theme.input
                    border.color: Theme.line
                    Text { id: t; anchors.centerIn: parent; text: modelData[0]; font.family: Theme.condensed; font.weight: Font.DemiBold; font.pixelSize: 11; color: modelData[1] ? "#04150a" : Theme.muted }
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 4
            KButton { Layout.fillWidth: true; implicitHeight: 34; text: "M"; tone: root.mute ? "error" : ""; tip: "Mute"; onClicked: App.audio.setParam(root.ch, "mute", !root.mute) }
            KButton { Layout.fillWidth: true; implicitHeight: 34; text: "S"; tone: root.solo ? "sel" : ""; tip: "Solo"; onClicked: App.audio.setParam(root.ch, "solo", !root.solo) }
        }
    }
}
