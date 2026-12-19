// SPDX-License-Identifier: GPL-3.0-or-later
// System Monitor + Hardware-Adaptive profile (white paper 6).
import QtQuick
import QtQuick.Layouts
import TildeSwitcher

Panel {
    id: root
    title: I18n.t("Pemantau Sistem")
    readonly property var mon: App.monitor
    headerRight: [KButton { implicitHeight: 34; text: I18n.t("Pengesanan perkakasan"); onClicked: UiBus.open("welcome") }]

    component Bar: RowLayout {
        id: bar
        property string label
        property real value
        property real max: 100
        property string txt
        Layout.fillWidth: true
        spacing: 10
        Label2 { text: bar.label; Layout.preferredWidth: 56 }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 10
            radius: 5
            color: Theme.input
            border.color: Theme.line
            clip: true
            Rectangle {
                height: parent.height
                width: parent.width * Math.max(0, Math.min(1, bar.value / bar.max))
                radius: 5
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0; color: Theme.green }
                    GradientStop { position: 0.75; color: Theme.yellow }
                    GradientStop { position: 1; color: Theme.red }
                }
            }
        }
        Text { text: bar.txt; color: Theme.ink; font.family: Theme.condensed; font.weight: Font.DemiBold; font.pixelSize: 15; Layout.preferredWidth: 72; horizontalAlignment: Text.AlignRight }
    }

    Bar { label: "CPU"; value: root.mon.cpuPercent; txt: root.mon.cpuPercent.toFixed(0) + "%" }
    Bar { label: "RAM"; value: root.mon.ramUsedGiB; max: Math.max(1, root.mon.ramTotalGiB); txt: root.mon.ramUsedGiB.toFixed(1) + " GB" }
    Bar { label: I18n.t("Suhu"); value: Math.max(0, root.mon.temperatureC); txt: root.mon.temperatureC < 0 ? "—" : root.mon.temperatureC.toFixed(0) + "°C" }
    Bar { label: "FPS"; value: root.mon.fps; max: root.mon.targetFps; txt: root.mon.fps.toFixed(1) + " / " + root.mon.targetFps }
    Bar { label: "Render"; value: root.mon.renderMs; max: 1000 / root.mon.targetFps; txt: root.mon.renderMs.toFixed(1) + " ms" }

    Flow {
        Layout.fillWidth: true
        spacing: 8
        Label2 { text: I18n.t("Profil"); height: 44; verticalAlignment: Text.AlignVCenter }
        VCombo {
            width: 230
            model: [{ value: "basic", text: "Basic · 2 " + I18n.t("input") + " · 720p30" },
                    { value: "standard", text: "Standard · 4 " + I18n.t("input") + " · 1080p30" },
                    { value: "pro", text: "Professional · 6 " + I18n.t("input") + " · 1080p60" }]
            current: App.profile
            onPicked: (v) => {
                if (v === App.profile) return
                UiBus.confirm(I18n.t("Tukar profil operasi?"),
                              I18n.t("Format Program dan bilangan input akan berubah. Perubahan ini memerlukan kelulusan operator dan tidak boleh dibuat semasa rakaman atau strim."),
                              I18n.t("Tukar profil"),
                              function () {
                                  if (!App.setProfile(v)) UiBus.toast(I18n.t("Hentikan rakaman dan strim dahulu."), "e")
                                  else UiBus.toast(I18n.t("Profil digunakan:") + " " + v, "s")
                              })
            }
        }
        Label2 { text: "Multiview"; height: 44; verticalAlignment: Text.AlignVCenter }
        VCombo {
            width: 100
            model: [{ value: 60, text: "60 Hz" }, { value: 30, text: "30 Hz" }, { value: 15, text: "15 Hz" }]
            current: App.multiviewRate
            onPicked: (v) => App.multiviewRate = v
        }
    }
    Text {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        color: Theme.muted
        font.pixelSize: 13
        text: I18n.t("Bingkai terlepas:") + " " + root.mon.droppedFrames + " · " + I18n.t("Semua nilai diukur daripada sistem pengendalian. Kualiti Program tidak pernah diubah secara automatik.")
    }
}
