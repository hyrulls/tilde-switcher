// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls

Item {
    property string text
    property bool hovered
    anchors.fill: parent
    ToolTip.visible: hovered && text !== ""
    ToolTip.text: text
    ToolTip.delay: 700
}
