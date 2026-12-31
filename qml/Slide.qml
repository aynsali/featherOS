import QtQuick
import "."

Rectangle {
    id: s
    property real value: 0
    property real low: 0
    signal moved(int v)
    height: 34
    radius: 17
    color: Theme.s2
    readonly property real at: (value - low) / (100 - low)
    Rectangle { height: 34; radius: 17; color: Theme.accent; width: 40 + (s.width - 40) * s.at }
    Rectangle {
        width: 40; height: 28; radius: 14; color: "#ffffff"; y: 3; x: (s.width - 46) * s.at + 3
        Label { anchors.centerIn: parent; text: Math.round(s.value) + "%"; size: 10.5; font.weight: Font.Bold; color: "#101613" }
    }
    MouseArea {
        anchors.fill: parent
        preventStealing: true
        function set(x) { var v = Math.round(s.low + Math.max(0, Math.min(1, (x - 20) / (width - 40))) * (100 - s.low)); if (v !== Math.round(s.value)) { s.value = v; s.moved(v) } }
        onPressed: function (m) { set(m.x) }
        onPositionChanged: function (m) { if (pressed) set(m.x) }
    }
}
