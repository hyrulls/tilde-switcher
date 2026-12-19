// SPDX-License-Identifier: GPL-3.0-or-later
// SuperSource: up to six sources in boxes over a background, sent as one picture
// (bus SSRC) to Program, recording, streaming and the virtual camera.
import QtQuick
import QtQuick.Layouts
import TildeSwitcher

Panel {
    id: root
    title: "SuperSource"
    readonly property var sw: App.switcher
    readonly property bool onAir: sw.program === 9
    headerRight: [
        Label2 { text: root.onAir ? "SSRC · ON AIR" : (root.sw.preview === 9 ? "SSRC · PREVIEW" : "SSRC · 9"); color: root.onAir ? Theme.red : root.sw.preview === 9 ? Theme.green : Theme.muted }
    ]

    function sourceModel() {
        var b = ["CAM1", "CAM2", "CAM3", "CAM4", "CAM5", "CAM6", "MP1", "BARS"]
        var m = [{ value: -1, text: I18n.t("— Kosong —") }]
        for (var i = 0; i < 8; ++i) m.push({ value: i, text: b[i] + " · " + I18n.src(i) })
        return m
    }

    GridLayout {
        Layout.fillWidth: true
        columns: root.width > 1100 ? 3 : 1
        columnSpacing: 18
        rowSpacing: 12

        ColumnLayout {
            spacing: 8
            Layout.alignment: Qt.AlignTop
            Label2 { text: I18n.t("SUSUN ATUR") }
            Flow {
                spacing: 8
                Layout.preferredWidth: 4 * 120
                Repeater {
                    model: [{ v: "2up", t: I18n.t("2 sebelah") }, { v: "2x2", t: "2 × 2" }, { v: "3x2", t: I18n.t("3 × 2 (6 kamera)") }, { v: "1+5", t: I18n.t("1 besar + 5") }]
                    LayoutIcon {
                        required property var modelData
                        layout: modelData.v
                        label: modelData.t
                        selected: root.sw.ssrcLayout === modelData.v
                        onClicked: root.sw.ssrcLayout = modelData.v
                    }
                }
            }
        }

        ColumnLayout {
            spacing: 6
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            Label2 { text: I18n.t("SUMBER SETIAP KOTAK") }
            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 8
                rowSpacing: 6
                Repeater {
                    model: 6
                    RowLayout {
                        required property int index
                        Layout.fillWidth: true
                        opacity: index < root.sw.ssrcBoxCount ? 1 : 0.35
                        spacing: 6
                        Text {
                            text: (index + 1)
                            color: Theme.hi
                            font.family: Theme.condensed
                            font.weight: Font.Bold
                            font.pixelSize: 16
                            Layout.preferredWidth: 16
                            horizontalAlignment: Text.AlignHCenter
                        }
                        VCombo {
                            Layout.fillWidth: true
                            enabled: index < root.sw.ssrcBoxCount
                            model: root.sourceModel()
                            current: root.sw.ssrcBoxes[index]
                            onPicked: (v) => root.sw.setSsrcBox(index, v)
                            Accessible.name: I18n.t("Kotak") + " " + (index + 1)
                        }
                    }
                }
            }
        }

        ColumnLayout {
            spacing: 8
            Layout.alignment: Qt.AlignTop
            Layout.preferredWidth: 300
            Label2 { text: I18n.t("PAPARAN") }
            Flow {
                Layout.fillWidth: true
                spacing: 8
                KButton { text: I18n.t("Label nama"); tone: root.sw.ssrcLabels ? "on" : ""; onClicked: root.sw.ssrcLabels = !root.sw.ssrcLabels
                          tip: I18n.t("Papar nama sumber di bawah setiap kotak") }
                KButton { text: I18n.t("Sorot penceramah"); tone: root.sw.ssrcHighlight ? "on" : ""; onClicked: root.sw.ssrcHighlight = !root.sw.ssrcHighlight
                          tip: I18n.t("Sempadan kuning pada kotak kamera yang saluran audionya sedang bercakap") }
            }
            Flow {
                Layout.fillWidth: true
                spacing: 8
                KButton { text: I18n.t("Sediakan dalam Preview"); sub: "9"; tone: root.sw.preview === 9 ? "pvw" : ""; onClicked: root.sw.setPreview(9) }
                KButton { text: I18n.t("Terus ke Program"); sub: "Shift+9"; tone: root.onAir ? "pgm" : ""; onClicked: root.sw.hotCut(9) }
            }
        }
    }
    Text {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        color: Theme.muted
        font.pixelSize: 13
        text: I18n.t("SuperSource dihantar sebagai satu gambar ke Program, rakaman, strim dan kamera maya (contohnya Google Meet). Sempadan kuning mengikut saluran audio yang dipautkan kepada kamera dalam tetapan saluran mixer.")
    }
}
