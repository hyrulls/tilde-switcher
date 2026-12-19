// SPDX-License-Identifier: GPL-3.0-or-later
// Themed combo box. model: [{value, text}]
import QtQuick
import QtQuick.Controls
import TildeSwitcher

ComboBox {
    id: root
    property var current
    signal picked(var value)
    textRole: "text"
    valueRole: "value"
    implicitHeight: 44
    font.family: Theme.family
    font.pixelSize: 15
    function indexOfCurrent() {
        for (var i = 0; i < model.length; ++i) if (model[i].value === current) return i
        return -1
    }
    currentIndex: indexOfCurrent()
    onActivated: (i) => {
        picked(model[i].value)
        // The engine is the source of truth: re-bind so a refused change snaps back.
        currentIndex = Qt.binding(indexOfCurrent)
    }
    background: Rectangle {
        radius: 6
        color: Theme.input
        border.color: root.activeFocus ? Theme.blue : Theme.line
    }
    contentItem: Text {
        leftPadding: 10
        rightPadding: 28
        text: root.displayText
        font: root.font
        color: root.enabled ? Theme.ink : Theme.muted
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    indicator: Text {
        x: root.width - width - 10
        anchors.verticalCenter: parent.verticalCenter
        text: "▾"
        color: Theme.muted
        font.pixelSize: 14
    }
    popup.background: Rectangle { color: Theme.panel2; border.color: Theme.line; radius: 6 }
    delegate: ItemDelegate {
        width: root.width
        highlighted: root.highlightedIndex === index
        contentItem: Text {
            text: modelData.text
            color: Theme.ink
            font.family: Theme.family
            font.pixelSize: 15
        }
        background: Rectangle { color: highlighted ? Theme.panel3 : "transparent" }
    }
}
