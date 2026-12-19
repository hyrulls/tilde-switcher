// SPDX-License-Identifier: GPL-3.0-or-later
// Device Manager (white paper 5.10): assign cameras, capture cards, files.
import QtQuick
import QtQuick.Layouts
import QtQuick.Dialogs
import TildeSwitcher

Sheet {
    id: root
    maxWidth: 1000
    title: I18n.t("Pengurus Peranti & Sumber")
    subtitle: I18n.t("Tetapkan kamera, capture card, fail video atau imej kepada setiap slot. Simulasi kehilangan signal untuk latihan operator.")
    property int fileSlot: -1

    function deviceModel() {
        var m = []
        var d = App.devices.videoDevices
        for (var i = 0; i < d.length; ++i) m.push({ value: d[i].id, text: d[i].name })
        return m
    }

    RowLayout {
        Layout.fillWidth: true
        Label2 { text: App.devices.videoDevices.length + " " + I18n.t("peranti video dikesan"); Layout.fillWidth: true }
        KButton { text: I18n.t("Imbas semula"); onClicked: App.devices.refresh() }
    }

    Repeater {
        model: App.sources
        delegate: Rectangle {
            id: slot
            required property int index
            required property var model
            visible: index < 6
            Layout.fillWidth: true
            implicitHeight: visible ? g.implicitHeight + 20 : 0
            radius: 10
            color: Theme.panel2
            border.color: Theme.line
            opacity: model.available ? 1 : 0.5
            GridLayout {
                id: g
                x: 10; y: 10; width: parent.width - 20
                columns: root.width > 760 ? 6 : 2
                columnSpacing: 8; rowSpacing: 6
                Text { text: model.bus; color: Theme.hi; font.family: Theme.condensed; font.weight: Font.Bold; font.pixelSize: 18; Layout.preferredWidth: 60 }
                VField { Layout.preferredWidth: 150; text: model.name; maximumLength: 32; onEditingFinished: App.sources.setName(slot.index, text); Accessible.name: I18n.t("Nama") }
                VCombo {
                    Layout.preferredWidth: 150
                    model: [{ value: "test", text: I18n.t("Simulasi") }, { value: "device", text: I18n.t("Peranti") },
                            { value: "file", text: I18n.t("Fail video") }, { value: "image", text: I18n.t("Imej") }]
                    current: slot.model.kind
                    onPicked: (v) => {
                        if (v === "test") App.sources.setSource(slot.index, "test", "")
                        else if (v === "device") {
                            var d = App.devices.videoDevices
                            if (d.length === 0) { UiBus.toast(I18n.t("Tiada kamera atau capture card dikesan."), "w"); return }
                            App.sources.setSource(slot.index, "device", d[0].id)
                        } else { root.fileSlot = slot.index; fileDialog.imageMode = v === "image"; fileDialog.open() }
                    }
                }
                VCombo {
                    Layout.fillWidth: true
                    visible: slot.model.kind === "device"
                    model: root.deviceModel()
                    current: App.sources.param(slot.index)
                    onPicked: (v) => App.sources.setSource(slot.index, "device", v)
                }
                Text {
                    visible: slot.model.kind !== "device"
                    Layout.fillWidth: true
                    text: slot.model.detail + (slot.model.available ? "" : " · " + I18n.t("Tidak tersedia dalam profil"))
                    color: Theme.muted; font.pixelSize: 13; elide: Text.ElideMiddle
                }
                Text { text: slot.model.format || "—"; color: Theme.muted; font.family: Theme.condensed; font.pixelSize: 14; Layout.preferredWidth: 110 }
                KButton {
                    Layout.preferredWidth: 100
                    text: slot.model.signal ? "SIGNAL OK" : I18n.t("TIADA SIGNAL")
                    tone: slot.model.signal ? "pvw" : "pgm"
                    tip: I18n.t("Klik untuk simulasi kehilangan / pemulihan signal")
                    onClicked: App.sources.setSimulatedLoss(slot.index, !slot.model.simulatedLoss)
                }
            }
        }
    }
    buttons: [KButton { text: I18n.t("Selesai"); tone: "sel"; onClicked: root.close() }]

    FileDialog {
        id: fileDialog
        property bool imageMode: false
        title: imageMode ? I18n.t("Imej") : I18n.t("Fail video")
        nameFilters: imageMode ? ["Images (*.png *.jpg *.jpeg *.webp *.bmp)"] : ["Video (*.mp4 *.mov *.mkv *.webm *.avi *.mxf *.ts)", "All files (*)"]
        onAccepted: {
            var path = App.localFile(selectedFile)
            if (App.sources.setSource(root.fileSlot, imageMode ? "image" : "file", path))
                UiBus.toast(I18n.t("Fail dimuatkan ke slot.") + " " + path, "s")
            else
                UiBus.toast(I18n.t("Fail tidak dapat dibuka."), "e")
        }
    }
}
