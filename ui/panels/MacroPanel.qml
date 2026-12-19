// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Layouts
import TildeSwitcher

Panel {
    id: root
    title: I18n.t("Makro")
    readonly property var mac: App.macros
    function pick(o) { return o ? (App.language === "en" ? o.en : o.ms) : "" }
    headerRight: [Label2 { text: root.mac.running ? I18n.t("Berjalan") + "…" : I18n.t("Sedia") }]

    GridLayout {
        Layout.fillWidth: true
        columns: 2; columnSpacing: 8; rowSpacing: 8
        Repeater {
            model: root.mac.macros
            KButton {
                required property var modelData
                Layout.fillWidth: true
                implicitHeight: 56
                text: root.pick(modelData.name)
                sub: root.pick(modelData.desc)
                tone: root.mac.runningId === modelData.id ? "sel" : ""
                onClicked: {
                    if (root.mac.running) { UiBus.toast(I18n.t("Makro lain sedang berjalan."), "w"); return }
                    root.mac.run(modelData.id)
                }
            }
        }
    }
    Text {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        color: Theme.muted
        font.pixelSize: 13
        text: I18n.t("Makro menjalankan urutan operasi automatik. Tekan Esc untuk menghentikan makro yang sedang berjalan. Makro tersuai: macros.json dalam folder data pengguna.")
    }
    Connections {
        target: root.mac
        function onFinished(id, completed) { UiBus.toast(completed ? I18n.t("Makro selesai.") : I18n.t("Makro dihentikan."), completed ? "s" : "w") }
    }
}
