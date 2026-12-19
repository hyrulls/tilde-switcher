// SPDX-License-Identifier: GPL-3.0-or-later
// Recording, streaming, virtual camera and Clean Feed (white paper 3.3, 5.8).
import QtQuick
import QtQuick.Layouts
import VirtualAtem

Panel {
    id: root
    title: I18n.t("Rakaman & Output")
    readonly property var out: App.outputs
    readonly property bool live: out.streamState === "live"
    headerRight: [Label2 { text: I18n.t("Storan") + ": " + App.formatBytes(root.out.diskFreeBytes) + " " + I18n.t("bebas") }]

    GridLayout {
        Layout.fillWidth: true
        columns: 2; columnSpacing: 8; rowSpacing: 8
        KButton {
            Layout.fillWidth: true; implicitHeight: 60; fontSize: 19
            text: root.out.recording ? "■ STOP REC" : (root.out.recordingStopping ? I18n.t("Menutup fail…") : "● REC")
            sub: root.out.recording ? App.formatDuration(root.out.recordingElapsedMs) : (root.out.iso ? "Program + ISO 6" : "Program · " + root.out.container.toUpperCase())
            tone: root.out.recording ? "pgm" : ""
            blink: root.out.recording
            enabled: !root.out.recordingStopping
            tip: I18n.t("Mula / henti rakaman Program (R)")
            onClicked: root.toggleRecording()
        }
        KButton {
            Layout.fillWidth: true; implicitHeight: 60; fontSize: 19
            text: root.out.streamState === "idle" || root.out.streamState === "error" ? "STREAM" : "■ STOP STREAM"
            sub: root.out.streamState === "connecting" ? I18n.t("Menyambung…") : root.live ? "LIVE · " + App.formatDuration(root.out.streamElapsedMs)
                 : root.out.streamProtocol.toUpperCase()
            tone: root.live ? "pgm" : root.out.streamState === "connecting" ? "warn" : root.out.streamState === "error" ? "error" : ""
            tip: I18n.t("Mula / henti penstriman")
            onClicked: root.toggleStreaming()
        }
    }
    Flow {
        Layout.fillWidth: true
        spacing: 8
        KButton { text: I18n.t("Tetapan strim"); onClicked: UiBus.open("stream") }
        KButton { text: "Virtual Camera"; sub: root.out.virtualCameraBusy ? I18n.t("Menyediakan…") : (root.out.virtualCamera ? "ON" : "")
                  tone: root.out.virtualCamera ? "on" : root.out.virtualCameraBusy ? "warn" : ""
                  enabled: !root.out.virtualCameraBusy
                  tip: root.out.virtualCameraInfo
                  onClicked: root.toggleVirtualCamera() }
        KButton { visible: root.out.virtualCameraWindows; text: I18n.t("Terbalikkan V-Cam"); tone: root.out.virtualCameraFlip ? "warn" : ""
                  tip: I18n.t("Gunakan hanya jika gambar kamera maya kelihatan terbalik dalam aplikasi mesyuarat")
                  onClicked: root.out.virtualCameraFlip = !root.out.virtualCameraFlip }
        KButton { text: "Clean Feed"; tone: root.out.cleanFeedMain ? "sel" : ""; tip: I18n.t("Clean Feed: output tanpa DSK")
                  onClicked: {
                      root.out.cleanFeedMain = !root.out.cleanFeedMain
                      UiBus.toast(root.out.cleanFeedMain ? I18n.t("Output utama ditukar ke Clean Feed: DSK (logo, lower third) tidak dihantar.")
                                                         : I18n.t("Output utama kembali ke Program penuh."), "w")
                  } }
        KButton { text: I18n.t("ISO 6 input"); tone: root.out.iso ? "warn" : ""; enabled: !root.out.recording
                  tip: I18n.t("Rakam setiap input secara berasingan (berat)")
                  onClicked: {
                      root.out.iso = !root.out.iso
                      if (root.out.iso) UiBus.toast(I18n.t("ISO recording 6 input + Program sangat berat (~63 GB/jam). Pastikan storan NVMe dan CPU mencukupi."), "w")
                  } }
        KButton { text: I18n.t("Folder rakaman"); onClicked: root.out.openRecordingFolder() }
    }
    GridLayout {
        Layout.fillWidth: true
        columns: 2; columnSpacing: 12; rowSpacing: 4
        Label2 { text: I18n.t("Rakaman") }
        Text { Layout.fillWidth: true; color: Theme.ink; font.family: Theme.condensed; font.weight: Font.DemiBold; font.pixelSize: 15; elide: Text.ElideMiddle
               text: root.out.recording ? App.formatBytes(root.out.recordingBytes) + " · " + root.out.recordingFile : I18n.t("Sedia") + " · " + root.out.recordingFolder }
        Label2 { text: I18n.t("Strim") }
        Text { Layout.fillWidth: true; color: Theme.ink; font.family: Theme.condensed; font.weight: Font.DemiBold; font.pixelSize: 15; elide: Text.ElideRight
               text: root.live ? (root.out.streamKbps > 0 ? (root.out.streamKbps / 1000).toFixed(1) + " Mbps" : root.out.streamBitrateKbps + " kbps") + " · " + root.out.streamUrl
                     : root.out.streamState === "connecting" ? I18n.t("Menyambung…") : I18n.t("Tidak aktif") }
        Label2 { text: "Encoder" }
        Text { color: Theme.ink; font.family: Theme.condensed; font.weight: Font.DemiBold; font.pixelSize: 15
               text: root.out.encoder + (root.out.hardwareEncoder ? " · " + I18n.t("perkakasan") : " · " + I18n.t("perisian")) }
    }
    Label2 { text: I18n.t("PUSTAKA RAKAMAN (sesi ini)") }
    Repeater {
        model: root.out.recordings
        Rectangle {
            required property var modelData
            Layout.fillWidth: true
            implicitHeight: 48
            radius: 8
            color: Theme.panel2
            border.color: Theme.line
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10; anchors.rightMargin: 6
                Column {
                    Layout.fillWidth: true
                    Text { text: modelData.name; color: Theme.hi; font.family: Theme.condensed; font.weight: Font.Bold; font.pixelSize: 14; elide: Text.ElideMiddle; width: parent.width }
                    Text { text: modelData.time + " · " + App.formatDuration(modelData.durationMs) + " · " + App.formatBytes(modelData.bytes); color: Theme.muted; font.pixelSize: 12 }
                }
                KButton { implicitHeight: 36; text: I18n.t("Main"); onClicked: Qt.openUrlExternally("file://" + modelData.file) }
            }
        }
    }
    Label2 { visible: root.out.recordings.length === 0; text: I18n.t("Belum ada rakaman.") }

    function toggleRecording() {
        if (out.recording) {
            UiBus.confirm(I18n.t("Hentikan rakaman?"), I18n.t("Rakaman akan ditutup dengan selamat dan disimpan ke folder rakaman."),
                          I18n.t("Henti rakaman"), function () { out.stopRecording() })
        } else if (out.startRecording()) {
            UiBus.toast(I18n.t("Rakaman Program bermula."), "s")
        } else {
            UiBus.toast(out.lastError, "e")
        }
    }
    function toggleVirtualCamera() {
        var on = !out.virtualCamera
        if (on && out.virtualCameraNeedsDriver) {
            UiBus.confirm(I18n.t("Pasang pemacu kamera maya?"),
                          I18n.t("Pemacu kamera maya (AkVirtualCamera) belum dipasang. Windows akan meminta kebenaran pentadbir untuk memasangnya dan mencipta kamera \"Virtual ATEM Studio\"."),
                          I18n.t("Pasang"), function () { UiBus.toast(I18n.t("Memasang pemacu kamera maya…"), ""); out.installVirtualCameraDriver() })
            return
        }
        if (out.setVirtualCameraEnabled(on))
            UiBus.toast(on ? (out.virtualCameraWindows ? I18n.t("Kamera maya dimulakan. Pilih \"Virtual ATEM Studio\" sebagai kamera dalam Google Meet.")
                                                       : I18n.t("Kamera maya aktif."))
                           : I18n.t("Kamera maya dimatikan."), on ? "s" : "")
    }
    function toggleStreaming() {
        if (out.streamState === "live" || out.streamState === "connecting") {
            UiBus.confirm(I18n.t("Hentikan penstriman?"), I18n.t("Penonton akan terputus daripada siaran langsung."),
                          I18n.t("Henti strim"), function () { out.stopStreaming() })
        } else {
            UiBus.open("stream", "start")
        }
    }
}
