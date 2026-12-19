// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import TildeSwitcher

TextField {
    id: root
    implicitHeight: 44
    font.family: Theme.family
    font.pixelSize: 15
    color: Theme.ink
    placeholderTextColor: Theme.muted
    selectByMouse: true
    leftPadding: 10
    background: Rectangle {
        radius: 6
        color: Theme.input
        border.color: root.activeFocus ? Theme.blue : Theme.line
    }
}
