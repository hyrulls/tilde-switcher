// SPDX-License-Identifier: GPL-3.0-or-later
// Colour system from white paper 5.2. Status never relies on colour alone:
// every state also changes a label.
pragma Singleton
import QtQuick

QtObject {
    readonly property bool dark: App.theme !== "light"

    readonly property color bg: dark ? "#0b0d10" : "#e6e9ee"
    readonly property color panel: dark ? "#14171c" : "#ffffff"
    readonly property color panel2: dark ? "#1b1f26" : "#f3f5f8"
    readonly property color panel3: dark ? "#232831" : "#e6e9ee"
    readonly property color line: dark ? "#2c323c" : "#d2d7de"
    readonly property color ink: dark ? "#e9edf2" : "#161b22"
    readonly property color muted: dark ? "#8f98a6" : "#5a6472"
    readonly property color input: dark ? "#0d1014" : "#f8f9fb"
    readonly property color hi: dark ? "#ffffff" : "#0e1217"
    readonly property color key1: dark ? "#2f353f" : "#ffffff"
    readonly property color key2: dark ? "#22272f" : "#e2e6ec"
    readonly property color keyHover1: dark ? "#384050" : "#ffffff"
    readonly property color keyHover2: dark ? "#272d37" : "#eef1f5"
    readonly property color keyText: dark ? "#cfd5de" : "#27303a"
    readonly property color topBar: dark ? "#0f1216" : "#ffffff"
    readonly property color shadow: dark ? "#66000000" : "#1a000000"

    // Signal colours — identical in both themes (white paper 5.2)
    readonly property color red: "#ff3b30"
    readonly property color green: "#2fd36b"
    readonly property color yellow: "#ffc21a"
    readonly property color blue: "#3aa0ff"
    readonly property color grey: "#4a515c"
    readonly property color monitorBar: "#0f1216"

    readonly property string family: "Barlow"
    readonly property string condensed: "Barlow Condensed"
}
