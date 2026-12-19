// SPDX-License-Identifier: GPL-3.0-or-later
// Audio mixer: 8 logical channels + master (white paper 3.2, 5.7).
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import TildeSwitcher

Panel {
    id: root
    title: I18n.t("Audio Mixer · 8 saluran logik")
    readonly property var au: App.audio
    property bool afvAll: false
    function refreshAfv() { afvAll = au.isAudioFollowVideo() }
    Component.onCompleted: refreshAfv()
    Connections { target: root.au; function onStateChanged() { root.refreshAfv() } }

    headerRight: [
        KButton { implicitHeight: 36; text: "Independent Audio"; tone: !root.afvAll ? "on" : ""
                  tip: I18n.t("Semua saluran ON: mikrofon tidak terputus apabila kamera ditukar")
                  onClicked: { root.au.independentAudio(); UiBus.toast(I18n.t("Independent Audio: semua saluran kekal aktif tanpa mengira kamera Program."), "s") } },
        KButton { implicitHeight: 36; text: "Audio-Follow-Video"; tone: root.afvAll ? "sel" : ""
                  tip: I18n.t("Saluran audio kamera mengikut video Program")
                  onClicked: { root.au.audioFollowVideo(); UiBus.toast(I18n.t("Audio-Follow-Video: CAM1, CAM2 dan MP1 mengikut sumber Program. Mikrofon kekal ON."), "s") } }
    ]

    ScrollView {
        Layout.fillWidth: true
        implicitHeight: strips.implicitHeight + 14
        ScrollBar.vertical.policy: ScrollBar.AlwaysOff
        contentWidth: strips.implicitWidth
        Row {
            id: strips
            spacing: 8
            Repeater {
                model: root.au
                ChannelStrip {
                    required property int index
                    required property var model
                    ch: index
                    name: model.name
                    desc: model.desc
                    mode: model.mode
                    faderDb: model.faderDb
                    levelDb: model.levelDb
                    peakDb: model.peakDb
                    clip: model.clip
                    mute: model.mute
                    solo: model.solo
                    eqActive: model.eqLow !== 0 || model.eqMid !== 0 || model.eqHigh !== 0
                    compOn: model.compOn
                    gateOn: model.gateOn
                    dimmed: root.au.anySolo && !model.solo
                    onOpenSettings: UiBus.open("channel", index)
                }
            }
            Rectangle {
                width: 124
                height: masterCol.implicitHeight + 16
                radius: 10
                color: Qt.rgba(1, 0.76, 0.1, Theme.dark ? 0.08 : 0.12)
                border.color: "#55ffc21a"
                ColumnLayout {
                    id: masterCol
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 6
                    Rectangle {
                        Layout.fillWidth: true; implicitHeight: 42; radius: 6; color: Theme.input; border.color: Theme.line
                        Column { anchors.centerIn: parent
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "MASTER"; color: Theme.hi; font.family: Theme.condensed; font.weight: Font.Bold; font.pixelSize: 15 }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "Program L/R"; color: Theme.muted; font.family: Theme.condensed; font.pixelSize: 12 } }
                    }
                    Rectangle { Layout.fillWidth: true; implicitHeight: 5; radius: 2; color: root.au.masterClip ? Theme.red : "#3a1210" }
                    RowLayout {
                        Layout.alignment: Qt.AlignHCenter
                        spacing: 6
                        Meter { levelDb: root.au.masterLevelDb; peakDb: root.au.masterPeakDb; implicitHeight: 170 }
                        Meter { levelDb: root.au.masterLevelDb - 0.4; peakDb: root.au.masterPeakDb; implicitHeight: 170 }
                        VSlider { orientation: Qt.Vertical; implicitHeight: 176; from: -60; to: 10; stepSize: 0.5
                                  bound: root.au.masterFaderDb; onMoved: root.au.masterFaderDb = value
                                  Accessible.name: I18n.t("Fader master") }
                    }
                    Text { Layout.alignment: Qt.AlignHCenter; color: Theme.muted; font.family: Theme.condensed; font.weight: Font.DemiBold; font.pixelSize: 13
                           text: root.au.masterFaderDb <= -59.5 ? "-∞" : (root.au.masterFaderDb > 0 ? "+" : "") + root.au.masterFaderDb.toFixed(1) + " dB" }
                    Row { Layout.alignment: Qt.AlignHCenter; spacing: 3
                        Repeater { model: ["LIM", "-1 dBFS"]
                            Rectangle { implicitWidth: lt.implicitWidth + 8; implicitHeight: 17; radius: 3; color: Theme.green
                                Text { id: lt; anchors.centerIn: parent; text: modelData; font.family: Theme.condensed; font.weight: Font.DemiBold; font.pixelSize: 11; color: "#04150a" } } } }
                    KButton { Layout.fillWidth: true; implicitHeight: 34; text: "MUTE"; tone: root.au.masterMute ? "error" : ""; onClicked: root.au.masterMute = !root.au.masterMute }
                }
            }
        }
    }
    Text {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        color: Theme.muted
        font.pixelSize: 13
        text: I18n.t("Klik nama saluran untuk sumber, gain, EQ, compressor, gate, delay dan routing. Meter dibaca daripada enjin audio (GStreamer level).") + (root.au.running ? "" : "  ⚠ " + root.au.status)
    }
}
