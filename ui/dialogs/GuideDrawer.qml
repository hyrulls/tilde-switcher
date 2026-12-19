// SPDX-License-Identifier: GPL-3.0-or-later
// Searchable bilingual user guide.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import TildeSwitcher
import "../qml/GuideContent.js" as Guide

Drawer {
    id: root
    edge: Qt.RightEdge
    width: Math.min(820, parent ? parent.width : 820)
    height: parent ? parent.height : 600
    property string query: ""
    readonly property var all: Guide.sections(App.language)
    readonly property var shown: all.filter(function (s) {
        var q = query.trim().toLowerCase()
        return q === "" || (s[0] + " " + s[1]).toLowerCase().indexOf(q) >= 0
    })
    background: Rectangle { color: Theme.panel; Rectangle { width: 1; height: parent.height; color: Theme.line } }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 14
            spacing: 10
            Text { text: I18n.t("Panduan Pengguna"); color: Theme.hi; font.family: Theme.condensed; font.weight: Font.Bold; font.pixelSize: 26; Layout.fillWidth: true }
            VField { id: search; Layout.preferredWidth: 220; placeholderText: I18n.t("Cari panduan…"); onTextChanged: root.query = text }
            KButton { text: I18n.t("Tutup"); onClicked: root.close() }
        }
        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.line }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0
            ListView {
                id: nav
                Layout.preferredWidth: root.width > 640 ? 210 : 0
                visible: root.width > 640
                Layout.fillHeight: true
                clip: true
                model: root.shown
                delegate: ItemDelegate {
                    width: nav.width
                    contentItem: Text { text: modelData[0]; color: Theme.ink; font.family: Theme.condensed; font.weight: Font.DemiBold; font.pixelSize: 15; wrapMode: Text.WordWrap }
                    background: Rectangle { color: hovered ? Theme.panel3 : "transparent"; radius: 6 }
                    onClicked: content.positionViewAtIndex(index, ListView.Beginning)
                }
            }
            Rectangle { visible: nav.visible; width: 1; Layout.fillHeight: true; color: Theme.line }
            ListView {
                id: content
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 4
                model: root.shown
                ScrollBar.vertical: ScrollBar {}
                delegate: Column {
                    width: content.width - 40
                    x: 22
                    spacing: 6
                    topPadding: 16
                    Text { text: modelData[0]; color: Theme.hi; font.family: Theme.condensed; font.weight: Font.Bold; font.pixelSize: 22; width: parent.width; wrapMode: Text.WordWrap }
                    Text { text: modelData[1]; textFormat: Text.RichText; color: Theme.ink; font.pixelSize: 15; lineHeight: 1.25; width: parent.width; wrapMode: Text.WordWrap }
                }
                footer: Item { height: 40 }
            }
        }
    }
    onOpened: search.forceActiveFocus()
}
