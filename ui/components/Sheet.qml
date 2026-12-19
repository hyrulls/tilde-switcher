// SPDX-License-Identifier: GPL-3.0-or-later
// Modal dialog frame used by every dialog.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import TildeSwitcher

Popup {
    id: root
    property string title
    property string subtitle
    default property alias content: body.data
    property alias buttons: foot.data
    property int maxWidth: 620
    modal: true
    focus: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(maxWidth, (parent ? parent.width : 800) - 32)
    height: Math.min(implicitHeight, (parent ? parent.height : 600) - 32)
    padding: 22
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    Overlay.modal: Rectangle { color: "#b3000000" }
    background: Rectangle { color: Theme.panel; border.color: Theme.line; radius: 14 }
    contentItem: Flickable {
        implicitHeight: col.implicitHeight
        contentHeight: col.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}
        ColumnLayout {
            id: col
            width: parent.width
            spacing: 10
            Text { text: root.title; color: Theme.hi; font.family: Theme.condensed; font.weight: Font.Bold; font.pixelSize: 27; Layout.fillWidth: true; wrapMode: Text.WordWrap }
            Text { visible: root.subtitle !== ""; text: root.subtitle; color: Theme.ink; font.pixelSize: 15; Layout.fillWidth: true; wrapMode: Text.WordWrap }
            ColumnLayout { id: body; Layout.fillWidth: true; spacing: 10 }
            Flow { id: foot; Layout.fillWidth: true; Layout.topMargin: 8; spacing: 8; layoutDirection: Qt.RightToLeft }
        }
    }
}
