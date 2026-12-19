// SPDX-License-Identifier: GPL-3.0-or-later
// Confirmation for critical actions (stop recording/stream, profile change).
import QtQuick
import TildeSwitcher

Sheet {
    id: root
    property var onAccept
    property string okText
    maxWidth: 520
    buttons: [
        KButton { text: root.okText || I18n.t("Ya"); tone: "pgm"; onClicked: { root.close(); if (root.onAccept) root.onAccept() } },
        KButton { text: I18n.t("Batal"); onClicked: root.close() }
    ]
    function ask(t, s, ok, cb) { title = t; subtitle = s; okText = ok; onAccept = cb; open() }
}
