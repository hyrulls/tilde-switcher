// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Layouts
import VirtualAtem

Rectangle {
    id: root
    readonly property var out: App.outputs
    readonly property bool onAir: out.recording || out.streamState === "live"
    color: Theme.topBar
    implicitHeight: flow.implicitHeight + 20
    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.line }

    Flow {
        id: flow
        x: 16; y: 10
        width: parent.width - 32
        spacing: 12

        Row {
            spacing: 10
            height: 44
            Image { source: "qrc:/icons/virtual-atem-studio.svg"; width: 38; height: 38; sourceSize: Qt.size(76, 76); anchors.verticalCenter: parent.verticalCenter }
            Column {
                anchors.verticalCenter: parent.verticalCenter
                Text { text: "VIRTUAL ATEM STUDIO"; color: Theme.hi; font.family: Theme.condensed; font.weight: Font.Bold; font.pixelSize: 21; font.letterSpacing: 0.8 }
                Text { text: "Live Production Switcher · v" + App.version; color: Theme.muted; font.family: Theme.condensed; font.pixelSize: 12 }
            }
        }
        Rectangle {
            height: 34; width: lamp.implicitWidth + 24; radius: 5
            anchors.verticalCenter: undefined
            y: 5
            color: root.onAir ? Theme.red : (Theme.dark ? "#1d0d0c" : "#f6e3e1")
            border.color: root.onAir ? "#ff8a80" : "#44ff3b30"
            Text { id: lamp; anchors.centerIn: parent; text: "ON AIR"; font.family: Theme.condensed; font.weight: Font.Bold; font.pixelSize: 16; font.letterSpacing: 2
                   color: root.onAir ? "#ffffff" : (Theme.dark ? "#6e2a26" : "#c9a19d") }
            Accessible.name: root.onAir ? "ON AIR" : "OFF AIR"
        }
        Row {
            spacing: 6; y: 8
            Chip { text: "REC " + App.formatDuration(root.out.recordingElapsedMs); state_: root.out.recording ? "live" : ""; tip: I18n.t("Status rakaman") }
            Chip { text: "STREAM " + (root.out.streamState === "live" ? App.formatDuration(root.out.streamElapsedMs) : root.out.streamState === "connecting" ? "…" : "OFF")
                   state_: root.out.streamState === "live" ? "live" : root.out.streamState === "connecting" ? "warn" : ""; tip: I18n.t("Status penstriman") }
            Chip { text: "V-CAM"; state_: root.out.virtualCamera ? "ok" : ""; tip: I18n.t("Status kamera maya") }
        }
        Row {
            spacing: 6; y: 8
            Chip { text: App.monitor.fps.toFixed(0) + " fps"; state_: App.monitor.fps >= App.monitor.targetFps * 0.9 ? "ok" : "warn"; tip: I18n.t("Kadar bingkai Program sebenar") }
            Chip { text: "CPU " + App.monitor.cpuPercent.toFixed(0) + "%"; state_: App.monitor.cpuPercent > 85 ? "warn" : "" }
            Chip { text: App.profile.toUpperCase() + " · " + App.outputFormat; tip: I18n.t("Profil operasi") }
        }
        Text {
            id: clock
            height: 44; verticalAlignment: Text.AlignVCenter
            color: Theme.hi; font.family: Theme.condensed; font.weight: Font.DemiBold; font.pixelSize: 24; font.letterSpacing: 1
            text: Qt.formatTime(new Date(), "HH:mm:ss")
            Timer { interval: 500; running: true; repeat: true; onTriggered: clock.text = Qt.formatTime(new Date(), "HH:mm:ss") }
        }
        Row {
            spacing: 0
            Accessible.name: I18n.t("Bahasa")
            KButton { implicitHeight: 40; text: "BM"; tone: App.language === "ms" ? "sel" : ""; tip: "Bahasa Melayu"; onClicked: App.language = "ms" }
            KButton { implicitHeight: 40; text: "EN"; tone: App.language === "en" ? "sel" : ""; tip: "English"; onClicked: App.language = "en" }
        }
        Row {
            spacing: 0
            Accessible.name: I18n.t("Mod paparan")
            KButton { implicitHeight: 40; text: I18n.t("Gelap"); tone: App.theme === "dark" ? "sel" : ""; onClicked: App.theme = "dark" }
            KButton { implicitHeight: 40; text: I18n.t("Terang"); tone: App.theme === "light" ? "sel" : ""; onClicked: App.theme = "light" }
        }
        KButton { implicitHeight: 40; text: I18n.t("Peranti"); tip: I18n.t("Pengurus peranti dan sumber input"); onClicked: UiBus.open("devices") }
        KButton { implicitHeight: 40; text: I18n.t("Lawatan"); tip: I18n.t("Lawatan berpandu antaramuka"); onClicked: UiBus.open("tour") }
        KButton { implicitHeight: 40; text: I18n.t("Panduan"); tone: "sel"; tip: I18n.t("Buka panduan pengguna (H)"); onClicked: UiBus.open("guide") }
    }
}
