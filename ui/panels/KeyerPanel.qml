// SPDX-License-Identifier: GPL-3.0-or-later
// Upstream keyer, PIP and downstream keyers (white paper 5.9).
import QtQuick
import QtQuick.Layouts
import QtQuick.Dialogs
import TildeSwitcher

Panel {
    id: root
    title: I18n.t("Keyer & Grafik")
    readonly property var sw: App.switcher
    headerRight: [Label2 { text: "USK · PIP · DSK" }]

    function sourceModel() {
        var m = []
        var b = ["CAM1", "CAM2", "CAM3", "CAM4", "CAM5", "CAM6", "MP1", "BARS"]
        for (var i = 0; i < 8; ++i) m.push({ value: i, text: b[i] + " · " + I18n.src(i) })
        return m
    }

    component Box: Rectangle {
        id: box
        default property alias inner: lay.data
        property string heading
        property bool onAir
        property string tip
        signal toggled()
        Layout.fillWidth: true
        implicitHeight: lay.implicitHeight + 24
        radius: 10
        color: Theme.panel2
        border.color: Theme.line
        ColumnLayout {
            id: lay
            x: 12; y: 12
            width: parent.width - 24
            spacing: 8
            RowLayout {
                Layout.fillWidth: true
                Text { text: box.heading; color: Theme.hi; font.family: Theme.condensed; font.weight: Font.Bold; font.pixelSize: 16; Layout.fillWidth: true }
                KButton { implicitWidth: 100; text: box.onAir ? "ON AIR" : "OFF"; tone: box.onAir ? "pgm" : ""; tip: box.tip; onClicked: box.toggled() }
            }
        }
    }

    Box {
        heading: "USK 1 · Key"
        onAir: root.sw.uskOnAir
        tip: "On Air: Upstream Keyer (C)"
        onToggled: root.sw.uskOnAir = !root.sw.uskOnAir
        GridLayout {
            Layout.fillWidth: true
            columns: 2; columnSpacing: 8; rowSpacing: 6
            Label2 { text: I18n.t("Jenis") }
            Label2 { text: I18n.t("Sumber fill") }
            VCombo { Layout.fillWidth: true; model: [{ value: "chroma", text: "Chroma Key" }, { value: "luma", text: "Luma Key" }]
                     current: root.sw.uskMode; onPicked: (v) => root.sw.uskMode = v }
            VCombo { Layout.fillWidth: true; model: root.sourceModel(); current: root.sw.uskFill; onPicked: (v) => root.sw.uskFill = v }
            Label2 { text: I18n.t("Warna kunci") }
            Label2 { text: "Spill suppression" }
            VCombo { Layout.fillWidth: true; model: [{ value: "green", text: I18n.t("Hijau") }, { value: "blue", text: I18n.t("Biru") }]
                     current: root.sw.uskKeyColor; onPicked: (v) => root.sw.uskKeyColor = v }
            VCombo { Layout.fillWidth: true; model: [{ value: true, text: I18n.t("Hidup") }, { value: false, text: I18n.t("Mati") }]
                     current: root.sw.uskSpill; onPicked: (v) => root.sw.uskSpill = v }
            Label2 { text: I18n.t("Ambang") + " " + root.sw.uskThreshold }
            Label2 { text: I18n.t("Kelembutan") + " " + root.sw.uskSoftness }
            VSlider { Layout.fillWidth: true; from: 0; to: 120; stepSize: 1; bound: root.sw.uskThreshold; onMoved: root.sw.uskThreshold = value }
            VSlider { Layout.fillWidth: true; from: 1; to: 120; stepSize: 1; bound: root.sw.uskSoftness; onMoved: root.sw.uskSoftness = value }
        }
    }

    Box {
        heading: "PIP · Picture-in-Picture"
        onAir: root.sw.pipOnAir
        tip: "On Air: PIP (P)"
        onToggled: root.sw.pipOnAir = !root.sw.pipOnAir
        GridLayout {
            Layout.fillWidth: true
            columns: 2; columnSpacing: 8; rowSpacing: 6
            Label2 { text: I18n.t("Sumber") }
            Label2 { text: I18n.t("Kedudukan") }
            VCombo { Layout.fillWidth: true; model: root.sourceModel(); current: root.sw.pipSource; onPicked: (v) => root.sw.pipSource = v }
            VCombo { Layout.fillWidth: true
                     model: [{ value: "br", text: I18n.t("Bawah kanan") }, { value: "bl", text: I18n.t("Bawah kiri") },
                             { value: "tr", text: I18n.t("Atas kanan") }, { value: "tl", text: I18n.t("Atas kiri") }]
                     current: root.sw.pipCorner; onPicked: (v) => root.sw.pipCorner = v }
            Label2 { text: I18n.t("Saiz") + " " + root.sw.pipSize + "%"; Layout.columnSpan: 2 }
            VSlider { Layout.columnSpan: 2; Layout.fillWidth: true; from: 15; to: 50; stepSize: 1; bound: root.sw.pipSize; onMoved: root.sw.pipSize = value }
        }
    }

    Box {
        heading: "DSK 1 · Logo"
        onAir: root.sw.dsk1OnAir
        tip: "On Air: logo (K)"
        onToggled: root.sw.dsk1OnAir = !root.sw.dsk1OnAir
        RowLayout {
            spacing: 8
            KButton { text: I18n.t("Muat logo (PNG/JPG)"); onClicked: logoDialog.open() }
            KButton { text: I18n.t("Logo lalai"); tone: root.sw.customLogo ? "" : "on"; onClicked: { root.sw.resetLogo(); UiBus.toast(I18n.t("Logo lalai digunakan."), "") } }
        }
    }

    Box {
        heading: "DSK 2 · Lower Third"
        onAir: root.sw.dsk2OnAir
        tip: "On Air: lower third (L)"
        onToggled: root.sw.dsk2OnAir = !root.sw.dsk2OnAir
        GridLayout {
            Layout.fillWidth: true
            columns: 2; columnSpacing: 8; rowSpacing: 6
            Label2 { text: I18n.t("Nama") }
            Label2 { text: I18n.t("Jawatan / tajuk") }
            VField { Layout.fillWidth: true; text: root.sw.lowerThirdName; maximumLength: 48; onTextEdited: root.sw.lowerThirdName = text }
            VField { Layout.fillWidth: true; text: root.sw.lowerThirdTitle; maximumLength: 60; onTextEdited: root.sw.lowerThirdTitle = text }
        }
        Label2 { text: I18n.t("Teks contoh. Gantikan dengan nama sebenar penceramah."); wrapMode: Text.WordWrap; Layout.fillWidth: true }
    }

    FileDialog {
        id: logoDialog
        title: I18n.t("Muat logo (PNG/JPG)")
        nameFilters: ["Images (*.png *.jpg *.jpeg *.webp)"]
        onAccepted: {
            if (root.sw.loadLogo(App.localFile(selectedFile)))
                UiBus.toast(I18n.t("Logo dimuatkan ke DSK 1."), "s")
            else
                UiBus.toast(I18n.t("Fail imej tidak dapat dibaca."), "e")
        }
    }
}
