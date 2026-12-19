// SPDX-License-Identifier: GPL-3.0-or-later
// Streaming settings. The stream key is kept in memory only and never saved.
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import TildeSwitcher

Sheet {
    id: root
    readonly property var out: App.outputs
    property bool startAfter: false
    title: I18n.t("Tetapan Penstriman")
    subtitle: I18n.t("Hantar Program ke YouTube, Facebook atau pelayan RTMP/SRT anda melalui GStreamer.")

    readonly property var presets: [
        { value: "youtube", text: "YouTube Live", url: "rtmp://a.rtmp.youtube.com/live2", proto: "rtmp" },
        { value: "facebook", text: "Facebook Live", url: "rtmps://live-api-s.facebook.com:443/rtmp/", proto: "rtmp" },
        { value: "rtmp", text: I18n.t("RTMP tersuai"), url: "", proto: "rtmp" },
        { value: "srt", text: I18n.t("SRT tersuai"), url: "srt://127.0.0.1:9000", proto: "srt" }]
    property string preset: "youtube"

    GridLayout {
        Layout.fillWidth: true
        columns: 2; columnSpacing: 10; rowSpacing: 6
        Label2 { text: "Platform" }
        Label2 { text: I18n.t("Bitrate video") }
        VCombo {
            Layout.fillWidth: true
            model: root.presets
            current: root.preset
            onPicked: (v) => {
                root.preset = v
                for (var i = 0; i < root.presets.length; ++i) if (root.presets[i].value === v) {
                    root.out.streamProtocol = root.presets[i].proto
                    if (root.presets[i].url !== "") url.text = root.presets[i].url
                    root.out.streamUrl = url.text
                }
            }
        }
        VCombo {
            Layout.fillWidth: true
            model: [{ value: 4500, text: "4500 kbps (1080p30)" }, { value: 6000, text: "6000 kbps (1080p60)" }, { value: 9000, text: I18n.t("9000 kbps (tinggi)") }]
            current: root.out.streamBitrateKbps
            onPicked: (v) => root.out.streamBitrateKbps = v
        }
        Label2 { text: I18n.t("URL pelayan"); Layout.columnSpan: 2 }
        VField { id: url; Layout.columnSpan: 2; Layout.fillWidth: true; text: root.out.streamUrl; onEditingFinished: root.out.streamUrl = text }
        Label2 { text: I18n.t("Kunci strim (tidak disimpan)"); Layout.columnSpan: 2 }
        VField { id: key; Layout.columnSpan: 2; Layout.fillWidth: true; echoMode: TextInput.Password; placeholderText: I18n.t("Tampal kunci strim di sini"); inputMethodHints: Qt.ImhSensitiveData | Qt.ImhNoPredictiveText }
    }
    Text { Layout.fillWidth: true; wrapMode: Text.WordWrap; color: Theme.muted; font.pixelSize: 13
           text: I18n.t("Gunakan rangkaian berwayar untuk produksi kritikal. Wi-Fi tidak disyorkan sebagai laluan utama.") }

    buttons: [
        KButton {
            text: I18n.t("Mula strim"); tone: "pgm"
            enabled: root.out.streamState === "idle" || root.out.streamState === "error"
            onClicked: {
                root.out.streamUrl = url.text
                if (root.out.startStreaming(key.text)) { UiBus.toast(I18n.t("Menyambung ke pelayan strim…"), ""); root.close() }
                else UiBus.toast(root.out.lastError, "e")
            }
        },
        KButton { text: I18n.t("Simpan"); onClicked: { root.out.streamUrl = url.text; App.saveSettings(); root.close() } }
    ]
}
