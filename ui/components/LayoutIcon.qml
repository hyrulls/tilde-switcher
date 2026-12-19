// SPDX-License-Identifier: GPL-3.0-or-later
// Miniature drawing of a SuperSource layout (same maths as Compositor::superSourceLayout).
import QtQuick
import TildeSwitcher

Rectangle {
    id: root
    property string layout: "2x2"
    property bool selected: false
    property string label
    signal clicked()
    implicitWidth: 112
    implicitHeight: 84
    radius: 8
    color: Theme.input
    border.width: selected ? 2 : 1
    border.color: selected ? Theme.yellow : (ma.containsMouse ? Theme.muted : Theme.line)
    Accessible.role: Accessible.Button
    Accessible.name: label

    function boxes(W, H) {
        var m = W * 0.03, g = W * 0.012, r = []
        function grid(cols, rows) {
            var w = (W - 2 * m - (cols - 1) * g) / cols, h = w * 9 / 16
            if (rows * h + (rows - 1) * g > H - 2 * m) { h = (H - 2 * m - (rows - 1) * g) / rows; w = h * 16 / 9 }
            var gw = cols * w + (cols - 1) * g, gh = rows * h + (rows - 1) * g, x0 = (W - gw) / 2, y0 = (H - gh) / 2
            for (var y = 0; y < rows; ++y) for (var x = 0; x < cols; ++x) r.push([x0 + x * (w + g), y0 + y * (h + g), w, h])
        }
        if (layout === "2up") grid(2, 1)
        else if (layout === "2x2") grid(2, 2)
        else if (layout === "3x2") grid(3, 2)
        else {
            var sw = (W - 2 * m - 4 * g) / 5, sh = sw * 9 / 16, bh = H - 2 * m - g - sh, bw = bh * 16 / 9
            if (bw > W - 2 * m) { bw = W - 2 * m; bh = bw * 9 / 16 }
            var top = (H - (bh + g + sh)) / 2
            r.push([(W - bw) / 2, top, bw, bh])
            for (var i = 0; i < 5; ++i) r.push([m + i * (sw + g), top + bh + g, sw, sh])
        }
        return r
    }
    Rectangle {
        id: screen
        x: 8; y: 6
        width: parent.width - 16
        height: width * 9 / 16
        radius: 3
        color: "#141a2a"
        Repeater {
            model: root.boxes(screen.width, screen.height)
            Rectangle {
                x: modelData[0]; y: modelData[1]; width: modelData[2]; height: modelData[3]
                radius: 1
                color: root.selected ? "#55ffc21a" : "#33ffffff"
                border.color: root.selected ? Theme.yellow : "#88ffffff"
                border.width: 1
            }
        }
    }
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 4
        text: root.label
        color: root.selected ? Theme.hi : Theme.muted
        font.family: Theme.condensed
        font.weight: Font.DemiBold
        font.pixelSize: 13
    }
    MouseArea { id: ma; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: root.clicked() }
}
