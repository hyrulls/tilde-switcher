// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import TildeSwitcher

Rectangle {
    id: root
    property string text
    property string state_: "" // "", live, ok, warn
    property string tip
    implicitHeight: 28
    implicitWidth: row.implicitWidth + 20
    radius: 14
    color: state_ === "live" ? "#3a0f0d" : Theme.panel3
    border.color: state_ === "live" ? "#88ff3b30" : Theme.line
    Row {
        id: row
        anchors.centerIn: parent
        spacing: 6
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 8; height: 8; radius: 4
            color: root.state_ === "live" ? Theme.red : root.state_ === "ok" ? Theme.green
                 : root.state_ === "warn" ? Theme.yellow : Theme.grey
        }
        Text {
            text: root.text
            font.family: Theme.condensed
            font.weight: Font.DemiBold
            font.pixelSize: 14
            color: root.state_ === "live" ? "#ffffff" : root.state_ === "warn" ? Theme.hi : Theme.muted
        }
    }
    HoverHandler { id: hh }
    ToolTipArea { text: root.tip; hovered: hh.hovered }
}
