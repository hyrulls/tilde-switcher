// SPDX-License-Identifier: GPL-3.0-or-later
// Channel processing: source, gain, 3-band EQ, compressor, gate, delay, routing.
import QtQuick
import QtQuick.Layouts
import TildeSwitcher

Sheet {
    id: root
    property int ch: 0
    property var c: ({})
    readonly property var au: App.audio
    maxWidth: 640
    title: I18n.t("Saluran") + " " + (ch + 1) + " · " + (c.name || "") + " · " + I18n.t(c.desc || "")
    function load(i) { ch = i; c = au.channel(i); open() }
    function set(k, v) { au.setParam(ch, k, v); c = au.channel(ch) }
    function deviceModel() {
        var m = [{ value: "sim", text: I18n.t("Simulasi") }, { value: "silence", text: I18n.t("Senyap") }]
        var d = App.devices.audioDevices
        for (var i = 0; i < d.length; ++i) m.push({ value: "dev:" + d[i].id, text: d[i].name })
        return m
    }

    component Row2: RowLayout {
        id: r
        property string label
        property real value
        property real from
        property real to
        property real step: 1
        property string key
        property string unit
        Layout.fillWidth: true
        Label2 { text: r.label; Layout.preferredWidth: 190 }
        VSlider { Layout.fillWidth: true; from: r.from; to: r.to; stepSize: r.step; bound: r.value; onMoved: root.set(r.key, value) }
        Text { text: (Math.round(r.value * 10) / 10) + " " + r.unit; color: Theme.ink; font.family: Theme.condensed; font.weight: Font.DemiBold; font.pixelSize: 15; Layout.preferredWidth: 70; horizontalAlignment: Text.AlignRight }
    }

    Label2 { text: I18n.t("Sumber audio") }
    VCombo {
        Layout.fillWidth: true
        model: root.deviceModel()
        current: root.c.sourceKind === "device" ? "dev:" + root.c.sourceParam : root.c.sourceKind
        onPicked: (v) => {
            if (v.indexOf("dev:") === 0) root.au.setSource(root.ch, "device", v.substring(4))
            else root.au.setSource(root.ch, v, "")
            root.c = root.au.channel(root.ch)
        }
    }
    Label2 { text: I18n.t("Kamera berkaitan (sorotan SuperSource)") }
    VCombo {
        Layout.fillWidth: true
        model: [{ value: -1, text: I18n.t("— Tiada —") }, { value: 0, text: "CAM1 · " + I18n.src(0) }, { value: 1, text: "CAM2 · " + I18n.src(1) },
                { value: 2, text: "CAM3 · " + I18n.src(2) }, { value: 3, text: "CAM4 · " + I18n.src(3) }, { value: 4, text: "CAM5 · " + I18n.src(4) },
                { value: 5, text: "CAM6 · " + I18n.src(5) }]
        current: root.c.camLink === undefined ? -1 : root.c.camLink
        onPicked: (v) => root.set("camLink", v)
    }
    Row2 { label: "Gain"; key: "gainDb"; from: -20; to: 20; value: root.c.gainDb || 0; unit: "dB" }
    Row2 { label: "EQ Low"; key: "eqLow"; from: -12; to: 12; value: root.c.eqLow || 0; unit: "dB" }
    Row2 { label: "EQ Mid"; key: "eqMid"; from: -12; to: 12; value: root.c.eqMid || 0; unit: "dB" }
    Row2 { label: "EQ High"; key: "eqHigh"; from: -12; to: 12; value: root.c.eqHigh || 0; unit: "dB" }
    RowLayout {
        Label2 { text: "Compressor"; Layout.preferredWidth: 190 }
        KButton { text: root.c.compOn ? I18n.t("Hidup") : I18n.t("Mati"); tone: root.c.compOn ? "pvw" : ""; onClicked: root.set("compOn", !root.c.compOn) }
    }
    Row2 { label: I18n.t("Ambang compressor"); key: "compThr"; from: -40; to: 0; value: root.c.compThr || -18; unit: "dBFS" }
    Row2 { label: I18n.t("Nisbah"); key: "compRatio"; from: 1; to: 10; step: 0.5; value: root.c.compRatio || 4; unit: ":1" }
    RowLayout {
        Label2 { text: "Noise gate"; Layout.preferredWidth: 190 }
        KButton { text: root.c.gateOn ? I18n.t("Hidup") : I18n.t("Mati"); tone: root.c.gateOn ? "pvw" : ""; onClicked: root.set("gateOn", !root.c.gateOn) }
    }
    Row2 { label: I18n.t("Ambang gate"); key: "gateThr"; from: -80; to: -20; value: root.c.gateThr || -50; unit: "dBFS" }
    Row2 { label: "Audio delay"; key: "delayMs"; from: 0; to: 500; step: 5; value: root.c.delayMs || 0; unit: "ms" }
    RowLayout {
        Label2 { text: "Routing"; Layout.preferredWidth: 190 }
        KButton { text: "Program"; tone: root.c.routePgm ? "on" : ""; onClicked: root.set("routePgm", !root.c.routePgm) }
        KButton { text: "Monitor"; tone: root.c.routeMon ? "on" : ""; onClicked: root.set("routeMon", !root.c.routeMon) }
    }
    buttons: [
        KButton { text: I18n.t("Selesai"); tone: "sel"; onClicked: root.close() },
        KButton { text: I18n.t("Set semula saluran"); onClicked: { root.au.resetChannel(root.ch); root.c = root.au.channel(root.ch) } }
    ]
}
