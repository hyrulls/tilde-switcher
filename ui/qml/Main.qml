// SPDX-License-Identifier: GPL-3.0-or-later
// Virtual ATEM Studio — main console window.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import VirtualAtem

ApplicationWindow {
    id: win
    width: 1680
    height: 1020
    minimumWidth: 960
    minimumHeight: 640
    visible: true
    title: "Virtual ATEM Studio " + App.version
    color: Theme.bg
    font.family: Theme.family

    readonly property var sw: App.switcher
    readonly property bool wide: width >= 1280
    readonly property var buses: ["CAM1", "CAM2", "CAM3", "CAM4", "CAM5", "CAM6", "MP1", "BARS", "BLK", "SSRC"]

    function inSsrc(i) {
        for (var b = 0; b < sw.ssrcBoxCount; ++b) if (sw.ssrcBoxes[b] === i) return true
        return false
    }
    function tallyOf(i) {
        if (i === sw.program || (sw.inTransition && i === sw.preview)) return "pgm"
        // Sources inside SuperSource are on air while SSRC is on Program (and cued while on Preview).
        if (inSsrc(i) && (sw.program === 9 || (sw.inTransition && sw.preview === 9))) return "pgm"
        if ((sw.uskOnAir && sw.uskFill === i) || (sw.pipOnAir && sw.pipSource === i)) return "pgm"
        if (i === sw.preview || (inSsrc(i) && sw.preview === 9)) return "pvw"
        return ""
    }
    function hasSignal(i) { return (App.sources.signalMask & (1 << i)) !== 0 }
    function available(i) { return i >= 6 || i < App.cameraCount }
    property double startedAt: Date.now()
    function settled() { return Date.now() - startedAt > 5000 } // no status toasts while inputs come up

    header: TopBar { id: topBar }

    // ---------------------------------------------------------------- console
    Flickable {
        id: flick
        anchors.fill: parent
        contentHeight: page.implicitHeight + 40
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: page
            x: 16
            y: 14
            width: flick.width - 32
            spacing: 14

            Rectangle { // performance warning (white paper 6.3): suggestions only
                Layout.fillWidth: true
                visible: App.monitor.overloaded
                implicitHeight: warnRow.implicitHeight + 20
                radius: 10
                color: "#3a2d06"
                border.color: "#88ffc21a"
                Flow {
                    id: warnRow
                    x: 14; y: 10; width: parent.width - 28
                    spacing: 10
                    Text { height: 44; verticalAlignment: Text.AlignVCenter; color: "#ffe7a3"; font.pixelSize: 15
                           text: "<b>" + I18n.t("Amaran prestasi:") + "</b> CPU " + App.monitor.cpuPercent.toFixed(0) + "% · " + App.monitor.fps.toFixed(0)
                                 + " fps. " + I18n.t("Kualiti Program tidak diubah secara automatik — pilih tindakan:") }
                    KButton { text: I18n.t("Kurangkan refresh Multiview"); tone: "warn"; onClicked: { App.multiviewRate = 15; App.monitor.acknowledge() } }
                    KButton { text: I18n.t("Matikan ISO"); enabled: App.outputs.iso && !App.outputs.recording; onClicked: { App.outputs.iso = false; App.monitor.acknowledge() } }
                    KButton { text: I18n.t("Abaikan"); onClicked: App.monitor.acknowledge() }
                }
            }

            GridLayout {
                id: monitors
                Layout.fillWidth: true
                columns: win.width >= 1100 ? 2 : 1
                columnSpacing: 14
                rowSpacing: 14
                MonitorPane {
                    id: previewPane
                    Layout.fillWidth: true
                    channel: "preview"
                    label: "PREVIEW"
                    accent: Theme.green
                    sourceName: win.buses[win.sw.preview] + " · " + I18n.src(win.sw.preview)
                    status: win.hasSignal(win.sw.preview) ? "SIGNAL OK" : I18n.t("TIADA SIGNAL")
                    statusColor: win.hasSignal(win.sw.preview) ? Theme.green : Theme.red
                    footer: App.outputFormat
                    footerRight: I18n.t("Klik sumber untuk sediakan · Space = CUT · Enter = AUTO")
                }
                MonitorPane {
                    id: programPane
                    Layout.fillWidth: true
                    channel: "program"
                    label: "PROGRAM"
                    accent: Theme.red
                    sourceName: win.buses[win.sw.program] + " · " + I18n.src(win.sw.program)
                    status: win.sw.ftbLevel > 0 ? (win.sw.ftbLevel >= 1 ? "FADE TO BLACK" : "FTB…") : win.sw.inTransition ? I18n.t("TRANSISI") : "LIVE"
                    statusColor: win.sw.ftbLevel > 0 || win.sw.inTransition ? Theme.yellow : Theme.red
                    progress: win.sw.position
                    footer: App.outputFormat + " · Output: " + (App.outputs.cleanFeedMain ? "Clean Feed" : "Program")
                    footerRight: "Keyer: " + ([win.sw.uskOnAir ? (win.sw.uskMode === "chroma" ? "Chroma" : "Luma") : "", win.sw.pipOnAir ? "PIP" : "",
                                              win.sw.dsk1OnAir ? "Logo" : "", win.sw.dsk2OnAir ? "Lower third" : ""].filter(function (x) { return x }).join(", ") || I18n.t("tiada"))
                }
            }

            GridLayout {
                id: multiview
                Layout.fillWidth: true
                columns: win.width >= 1100 ? 9 : 3
                columnSpacing: 8
                rowSpacing: 8
                Repeater {
                    model: 9 // CAM1–6, MP1, SSRC, Clean Feed
                    MultiviewTile {
                        required property int index
                        readonly property int src: index < 7 ? index : index === 7 ? 9 : -1
                        Layout.fillWidth: true
                        channel: index < 7 ? "mv" + index : index === 7 ? "mvssrc" : "mvclean"
                        bus: src >= 0 ? win.buses[src] : "CLEAN"
                        name: src >= 0 ? I18n.src(src) : "Clean Feed"
                        tally: src >= 0 ? win.tallyOf(src) : ""
                        lost: src >= 0 && src < 6 && !win.hasSignal(src) && win.available(src)
                        available: src < 0 || win.available(src)
                        onClicked: if (src >= 0) win.sw.setPreview(src)
                        onDoubleClicked: if (src >= 0) win.sw.hotCut(src)
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: win.wide ? 2 : 1
                columnSpacing: 14
                rowSpacing: 14
                SwitcherPanel { id: switcherPanel; Layout.fillWidth: true; Layout.preferredWidth: 3; Layout.alignment: Qt.AlignTop }
                KeyerPanel { id: keyerPanel; Layout.fillWidth: true; Layout.preferredWidth: 2; Layout.alignment: Qt.AlignTop }
            }

            SuperSourcePanel { id: ssrcPanel; Layout.fillWidth: true }

            GridLayout {
                Layout.fillWidth: true
                columns: win.wide ? 3 : 1
                columnSpacing: 14
                rowSpacing: 14
                OutputPanel { id: outputPanel; Layout.fillWidth: true; Layout.alignment: Qt.AlignTop; Layout.preferredWidth: 1 }
                MacroPanel { id: macroPanel; Layout.fillWidth: true; Layout.alignment: Qt.AlignTop; Layout.preferredWidth: 1 }
                SystemPanel { id: systemPanel; Layout.fillWidth: true; Layout.alignment: Qt.AlignTop; Layout.preferredWidth: 1 }
            }

            MixerPanel { id: mixerPanel; Layout.fillWidth: true }
        }
    }

    // ---------------------------------------------------------------- overlays
    ConfirmDialog { id: confirmDialog }
    WelcomeDialog { id: welcome; onTourRequested: tour.start() }
    DeviceDialog { id: devices }
    StreamDialog { id: streamDialog }
    ChannelDialog { id: channelDialog }
    GuideDrawer { id: guide }
    ToastHost { id: toasts; anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 16 }
    TourOverlay {
        id: tour
        flick: flick
        steps: [
            { item: previewPane, ms: ["Monitor Preview", "Bingkai hijau: sumber yang sedang anda sediakan. Penonton belum melihatnya."], en: ["Preview Monitor", "Green frame: the source you are cueing up. Viewers cannot see it yet."] },
            { item: programPane, ms: ["Monitor Program", "Bingkai merah: output langsung yang dirakam, distrim dan dihantar ke kamera maya."], en: ["Program Monitor", "Red frame: the live output that is recorded, streamed and sent to the virtual camera."] },
            { item: multiview, ms: ["Multiview & Tally", "Semua input sekali pandang. Merah = di Program, hijau = di Preview. Klik untuk Preview, klik dua kali untuk terus ke udara."], en: ["Multiview & Tally", "Every input at a glance. Red = on Program, green = on Preview. Click to cue, double-click to go to air."] },
            { item: switcherPanel, ms: ["Switcher M/E", "Pilih kamera pada baris PREVIEW (atau 1–6), pilih transisi, kemudian CUT (Space) atau AUTO (Enter). T-Bar untuk kawalan manual."], en: ["Switcher M/E", "Pick a camera on the PREVIEW row (or 1–6), choose a transition, then CUT (Space) or AUTO (Enter). The T-Bar gives manual control."] },
            { item: ssrcPanel, ms: ["SuperSource", "Susun sehingga 6 kamera dalam satu gambar (2 sebelah, 2×2, 3×2, 1 besar + 5). Hantar ke Program dengan bus SSRC atau kekunci 9 — sesuai untuk Google Meet melalui kamera maya."], en: ["SuperSource", "Arrange up to 6 cameras in one picture (side by side, 2×2, 3×2, 1 large + 5). Send it to Program with the SSRC bus or key 9 — ideal for Google Meet through the virtual camera."] },
            { item: keyerPanel, ms: ["Keyer & Grafik", "Chroma key, PIP, logo dan lower third. Butang bertukar merah ON AIR apabila aktif."], en: ["Keyers & Graphics", "Chroma key, PIP, logo and lower third. Buttons turn red ON AIR when active."] },
            { item: outputPanel, ms: ["Rakaman & Output", "REC merakam Program ke fail. STREAM, Virtual Camera dan Clean Feed di sini."], en: ["Recording & Output", "REC records Program to a file. STREAM, Virtual Camera and Clean Feed live here."] },
            { item: systemPanel, ms: ["Pemantau Sistem", "CPU, RAM, suhu dan FPS sebenar. Tukar profil operasi di sini."], en: ["System Monitor", "Real CPU, RAM, temperature and FPS. Change the operating profile here."] },
            { item: mixerPanel, ms: ["Audio Mixer", "Lapan saluran dengan fader, mute, solo dan DSP. Gunakan Independent Audio untuk persidangan."], en: ["Audio Mixer", "Eight channels with faders, mute, solo and DSP. Use Independent Audio for conferences."] },
            { item: topBar, ms: ["Bar atas", "Status ON AIR, bahasa BM/EN, mod Gelap/Terang, Peranti dan Panduan (H). Selamat bersiaran!"], en: ["Top bar", "ON AIR status, BM/EN language, Dark/Light mode, Devices and the Guide (H). Happy broadcasting!"] }
        ]
    }

    Connections {
        target: UiBus
        function onToastRequested(text, kind) { toasts.show(text, kind) }
        function onConfirmRequested(title, text, okText, onAccept) { confirmDialog.ask(title, text, okText, onAccept) }
        function onOpenRequested(what, arg) {
            if (what === "guide") guide.open()
            else if (what === "tour") tour.start()
            else if (what === "devices") devices.open()
            else if (what === "stream") streamDialog.open()
            else if (what === "channel") channelDialog.load(arg)
            else if (what === "welcome") welcome.open()
        }
    }
    Connections {
        target: App.switcher
        function onRejected(source) { toasts.show(win.buses[source] + " " + I18n.t("tidak tersedia dalam profil") + " " + App.profile.toUpperCase() + ".", "w") }
    }
    Connections {
        target: App.outputs
        function onErrorOccurred(message) { if (message !== "driver-missing") toasts.show(message, "e") }
        function onRecordingSaved(file) { toasts.show(I18n.t("Rakaman ditutup dengan selamat:") + " " + file, "s") }
    }
    Connections {
        target: App.sources
        function onSourceStatusChanged(slot, signal) {
            if (slot < App.cameraCount && win.settled())
                toasts.show(win.buses[slot] + ": " + (signal ? I18n.t("signal dipulihkan.") : I18n.t("signal hilang.")), signal ? "s" : "e")
        }
    }

    // ---------------------------------------------------------------- keyboard (white paper 5.11)
    readonly property bool typing: activeFocusItem && activeFocusItem.hasOwnProperty("cursorPosition")
    readonly property bool modal: confirmDialog.visible || welcome.visible || devices.visible || streamDialog.visible || channelDialog.visible || guide.visible || tour.visible
    Repeater {
        model: [["1", 0], ["2", 1], ["3", 2], ["4", 3], ["5", 4], ["6", 5], ["7", 6], ["8", 7], ["0", 8], ["9", 9]]
        Item {
            required property var modelData
            Shortcut { sequence: modelData[0]; enabled: !win.typing && !win.modal; onActivated: win.sw.setPreview(modelData[1]) }
            Shortcut { sequence: "Shift+" + modelData[0]; enabled: !win.typing && !win.modal; onActivated: win.sw.hotCut(modelData[1]) }
        }
    }
    Shortcut { sequence: "Space"; enabled: !win.typing && !win.modal; onActivated: win.sw.cut() }
    Shortcut { sequences: ["Return", "Enter"]; enabled: !win.typing && !win.modal; onActivated: win.sw.autoTransition() }
    Shortcut { sequence: "F"; enabled: !win.typing && !win.modal; onActivated: win.sw.toggleFtb() }
    Shortcut { sequence: "C"; enabled: !win.typing && !win.modal; onActivated: win.sw.uskOnAir = !win.sw.uskOnAir }
    Shortcut { sequence: "P"; enabled: !win.typing && !win.modal; onActivated: win.sw.pipOnAir = !win.sw.pipOnAir }
    Shortcut { sequence: "K"; enabled: !win.typing && !win.modal; onActivated: win.sw.dsk1OnAir = !win.sw.dsk1OnAir }
    Shortcut { sequence: "L"; enabled: !win.typing && !win.modal; onActivated: win.sw.dsk2OnAir = !win.sw.dsk2OnAir }
    Shortcut { sequence: "R"; enabled: !win.typing && !win.modal; onActivated: outputPanel.toggleRecording() }
    Shortcut { sequences: ["H", "F1"]; enabled: !win.typing && !win.modal; onActivated: guide.open() }
    Shortcut { sequence: "Escape"; onActivated: { if (App.macros.running) App.macros.stop(); if (tour.visible) tour.stop() } }

    // Confirm before quitting while on air, so recordings are never cut off by accident.
    property bool allowClose: false
    onClosing: (close) => {
        if (!allowClose && (App.outputs.recording || App.outputs.streamState === "live")) {
            close.accepted = false
            confirmDialog.ask(I18n.t("Keluar semasa ON AIR?"), I18n.t("Rakaman akan ditutup dengan selamat dan strim dihentikan sebelum aplikasi ditutup."),
                              I18n.t("Keluar"), function () { win.allowClose = true; win.close() })
        }
    }

    Component.onCompleted: if (App.firstRun) welcome.open()
}
