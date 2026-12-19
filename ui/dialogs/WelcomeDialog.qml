// SPDX-License-Identifier: GPL-3.0-or-later
// First run + hardware detection (white paper 6.1–6.2).
import QtQuick
import QtQuick.Layouts
import VirtualAtem

Sheet {
    id: root
    readonly property var hw: App.hardware
    signal tourRequested()
    maxWidth: 900
    title: I18n.t("Selamat datang ke Virtual ATEM Studio")
    subtitle: I18n.t("Sistem telah mengesan perkakasan komputer ini dan mencadangkan profil operasi.")
    onOpened: hw.detect(App.outputs.recordingFolder)

    GridLayout {
        Layout.fillWidth: true
        columns: width > 560 ? 3 : 1
        columnSpacing: 8; rowSpacing: 8
        Repeater {
            model: [
                { k: "CPU", v: root.hw.logicalCores + " " + I18n.t("teras logik"), d: root.hw.cpuModel },
                { k: "RAM", v: root.hw.ramGiB.toFixed(1) + " GB", d: root.hw.os },
                { k: "GPU", v: root.hw.gpu, d: root.hw.hardwareEncoders.length ? I18n.t("Encoder perkakasan:") + " " + root.hw.hardwareEncoders.join(", ") : I18n.t("Tiada encoder perkakasan — encoder perisian digunakan") },
                { k: I18n.t("Peranti video"), v: String(root.hw.captureDevices), d: I18n.t("kamera / capture card dikesan") },
                { k: I18n.t("Peranti audio"), v: String(root.hw.audioDevices), d: I18n.t("input audio dikesan") },
                { k: I18n.t("Storan bebas"), v: root.hw.storageFreeGiB.toFixed(0) + " GB", d: App.outputs.recordingFolder }
            ]
            Rectangle {
                required property var modelData
                Layout.fillWidth: true
                implicitHeight: c.implicitHeight + 20
                radius: 10
                color: Theme.panel2
                border.color: Theme.line
                Column {
                    id: c
                    x: 10; y: 10; width: parent.width - 20
                    spacing: 2
                    Label2 { text: modelData.k }
                    Text { text: modelData.v; color: Theme.hi; font.family: Theme.condensed; font.weight: Font.Bold; font.pixelSize: 20; width: parent.width; wrapMode: Text.WordWrap }
                    Text { text: modelData.d; color: Theme.muted; font.pixelSize: 12; width: parent.width; wrapMode: Text.WordWrap }
                }
            }
        }
    }
    Text {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        color: Theme.ink
        font.pixelSize: 15
        textFormat: Text.StyledText
        text: I18n.t("Profil dicadangkan:") + " <b>" + root.hw.recommendedProfile.toUpperCase() + "</b>. "
              + I18n.t("Profil ialah sasaran perancangan, bukan jaminan prestasi — sahkan dengan ujian beban sebenar (Pemantau Sistem).")
    }
    buttons: [
        KButton { text: I18n.t("Mula lawatan berpandu"); tone: "sel"; onClicked: { App.firstRun = false; root.close(); root.tourRequested() } },
        KButton { text: I18n.t("Guna profil dicadangkan"); onClicked: {
            App.firstRun = false; root.close()
            if (!App.setProfile(root.hw.recommendedProfile)) UiBus.toast(I18n.t("Hentikan rakaman dan strim dahulu."), "e")
            else UiBus.toast(I18n.t("Profil digunakan:") + " " + root.hw.recommendedProfile, "s") } },
        KButton { text: I18n.t("Terus ke konsol"); onClicked: { App.firstRun = false; root.close() } }
    ]
}
