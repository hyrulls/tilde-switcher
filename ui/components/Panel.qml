// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Layouts
import TildeSwitcher

Rectangle {
    id: root
    property string title
    property alias headerRight: right.data
    default property alias content: body.data
    color: Theme.panel
    border.color: Theme.line
    radius: 12
    implicitHeight: body.implicitHeight + head.height + 30
    implicitWidth: body.implicitWidth + 28

    RowLayout {
        id: head
        x: 14; y: 12
        width: parent.width - 28
        height: 30
        Text {
            text: root.title
            font.family: Theme.condensed
            font.weight: Font.Bold
            font.pixelSize: 18
            color: Theme.hi
        }
        Item { Layout.fillWidth: true }
        Row { id: right; spacing: 8; Layout.alignment: Qt.AlignVCenter }
    }
    ColumnLayout {
        id: body
        x: 14
        y: head.y + head.height + 8
        width: parent.width - 28
        spacing: 10
    }
}
