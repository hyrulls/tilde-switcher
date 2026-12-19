// SPDX-License-Identifier: GPL-3.0-or-later
// Switcher M/E 1: Program/Preview buses, transitions, T-bar (white paper 5.4–5.6).
import QtQuick
import QtQuick.Layouts
import TildeSwitcher

Panel {
    id: root
    title: "Switcher M/E 1"
    readonly property var sw: App.switcher
    readonly property var buses: ["CAM1", "CAM2", "CAM3", "CAM4", "CAM5", "CAM6", "MP1", "BARS", "BLK", "SSRC"]
    readonly property var keys: ["1", "2", "3", "4", "5", "6", "7", "8", "0", "9"]
    readonly property bool narrow: width < 720
    function available(i) { return i >= 6 || i < App.cameraCount }
    function typeName(t) { return t.toUpperCase() }
    headerRight: [
        Text {
            text: root.sw.transitionType.toUpperCase() + (root.sw.transitionType === "cut" ? "" : " · " + (root.sw.durationMs / 1000).toFixed(root.sw.durationMs % 1000 ? 2 : 1) + " s")
            color: Theme.muted; font.family: Theme.condensed; font.weight: Font.DemiBold; font.pixelSize: 14
        }
    ]

    Repeater {
        model: [{ key: "pgm", label: "PROGRAM", color: Theme.red }, { key: "pvw", label: "PREVIEW", color: Theme.green }]
        delegate: GridLayout {
            id: busRow
            required property var modelData
            Layout.fillWidth: true
            columns: root.narrow ? 5 : 11
            columnSpacing: 6
            rowSpacing: 6
            Text {
                text: busRow.modelData.label
                color: busRow.modelData.color
                font.family: Theme.condensed; font.weight: Font.Bold; font.pixelSize: 14; font.letterSpacing: 1
                Layout.preferredWidth: 76
                Layout.columnSpan: root.narrow ? 5 : 1
            }
            Repeater {
                model: 10
                KButton {
                    required property int index
                    Layout.fillWidth: true
                    Layout.minimumWidth: 52
                    text: root.buses[index]
                    enabled: root.available(index)
                    tone: busRow.modelData.key === "pgm" ? (root.sw.program === index ? "pgm" : "")
                                                         : (root.sw.preview === index ? "pvw" : "")
                    tip: root.buses[index] + " · " + I18n.src(index) + " — "
                         + (busRow.modelData.key === "pgm" ? I18n.t("Potong terus ke Program") + " (Shift+" + root.keys[index] + ")"
                                                           : I18n.t("Sediakan dalam Preview") + " (" + root.keys[index] + ")")
                    onClicked: busRow.modelData.key === "pgm" ? root.sw.hotCut(index) : root.sw.setPreview(index)
                }
            }
        }
    }

    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.line }

    GridLayout {
        Layout.fillWidth: true
        columns: root.narrow ? 1 : 2
        columnSpacing: 16
        rowSpacing: 12

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 10
            Label2 { text: I18n.t("JENIS TRANSISI") }
            GridLayout {
                Layout.fillWidth: true
                columns: root.narrow ? 3 : 6
                columnSpacing: 6; rowSpacing: 6
                Repeater {
                    model: ["cut", "mix", "dip", "wipe", "stinger", "fade"]
                    KButton {
                        required property string modelData
                        Layout.fillWidth: true
                        text: modelData.toUpperCase()
                        tone: root.sw.transitionType === modelData ? "sel" : ""
                        tip: I18n.t("Jenis transisi untuk AUTO / T-Bar")
                        onClicked: root.sw.transitionType = modelData
                    }
                }
            }
            Flow {
                Layout.fillWidth: true
                spacing: 8
                Label2 { text: I18n.t("Corak wipe"); height: 44; verticalAlignment: Text.AlignVCenter }
                VCombo {
                    width: 170
                    enabled: root.sw.transitionType === "wipe"
                    model: [{ value: "h", text: I18n.t("Kiri → Kanan") }, { value: "v", text: I18n.t("Atas → Bawah") },
                            { value: "iris", text: I18n.t("Bulatan (iris)") }, { value: "diag", text: I18n.t("Pepenjuru") }]
                    current: root.sw.wipePattern
                    onPicked: (v) => root.sw.wipePattern = v
                }
                Label2 { text: I18n.t("Warna DIP"); height: 44; verticalAlignment: Text.AlignVCenter }
                VCombo {
                    width: 160
                    enabled: root.sw.transitionType === "dip"
                    model: [{ value: "#ff3b30", text: I18n.t("Merah jenama") }, { value: "#ffffff", text: I18n.t("Putih") },
                            { value: "#1f7fe0", text: I18n.t("Biru") }, { value: "#000000", text: I18n.t("Hitam") }]
                    current: String(root.sw.dipColor)
                    onPicked: (v) => root.sw.dipColor = v
                }
            }
            Label2 { text: I18n.t("TEMPOH") }
            Flow {
                Layout.fillWidth: true
                spacing: 6
                Repeater {
                    model: [250, 500, 1000, 2000]
                    KButton {
                        required property int modelData
                        text: modelData < 1000 ? modelData + " ms" : (modelData / 1000) + " s"
                        tone: root.sw.durationMs === modelData ? "sel" : ""
                        onClicked: root.sw.durationMs = modelData
                    }
                }
                Label2 { text: I18n.t("Tersuai (ms)"); height: 44; verticalAlignment: Text.AlignVCenter; leftPadding: 6 }
                VField {
                    width: 100
                    text: root.sw.durationMs
                    validator: IntValidator { bottom: 40; top: 10000 }
                    onEditingFinished: root.sw.durationMs = parseInt(text)
                }
                Label2 { text: "FTB"; height: 44; verticalAlignment: Text.AlignVCenter; leftPadding: 6 }
                VCombo {
                    width: 90
                    model: [{ value: 500, text: "0.5 s" }, { value: 1000, text: "1 s" }, { value: 2000, text: "2 s" }]
                    current: root.sw.ftbRateMs
                    onPicked: (v) => root.sw.ftbRateMs = v
                    Accessible.name: I18n.t("Kadar Fade to Black")
                }
            }
        }

        RowLayout {
            spacing: 12
            Layout.alignment: Qt.AlignTop
            Rectangle {
                implicitWidth: 68
                implicitHeight: 240
                radius: 10
                color: Theme.input
                border.color: Theme.line
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    Label2 { text: "T-BAR"; Layout.alignment: Qt.AlignHCenter }
                    VSlider {
                        id: tbar
                        big: true
                        orientation: Qt.Vertical
                        Layout.fillHeight: true
                        Layout.alignment: Qt.AlignHCenter
                        from: 0; to: 1; stepSize: 0
                        bound: root.sw.tbarValue
                        onMoved: root.sw.setTbar(value)
                        Accessible.name: I18n.t("T-Bar transisi manual")
                    }
                }
            }
            ColumnLayout {
                spacing: 8
                Layout.preferredWidth: 130
                KButton { Layout.fillWidth: true; implicitHeight: 66; fontSize: 21; text: "CUT"; sub: "Space"; tone: "cut"
                          tip: I18n.t("CUT: tukar Preview ke Program serta-merta (Space)"); onClicked: root.sw.cut() }
                KButton { Layout.fillWidth: true; implicitHeight: 66; fontSize: 21; text: "AUTO"; sub: "Enter"; tone: "auto"
                          blink: root.sw.inTransition
                          tip: I18n.t("AUTO: jalankan transisi pilihan (Enter)"); onClicked: root.sw.autoTransition() }
                KButton { Layout.fillWidth: true; text: "FTB"; sub: "F"; tone: root.sw.ftbActive ? "error" : ""; blink: root.sw.ftbActive
                          tip: "Fade to Black (F)"; onClicked: root.sw.toggleFtb() }
                KButton { Layout.fillWidth: true; text: "SWAP"; tip: I18n.t("Tukar Preview dan Program tanpa transisi"); onClicked: root.sw.swap() }
            }
        }
    }
}
