import QtQuick
import "."

Rectangle {
    id: s
    property real value: 0
    property real low: 0
    signal moved(int v)
    height: 30
    radius: 15
    color: Theme.s2
    readonly property real at: (value - low) / (100 - low)
    Rectangle { height: 30; radius: 15; color: Theme.accent; width: 30 + (s.width - 30) * s.at }
    Rectangle { width: 30; height: 30; radius: 15; color: "#ffffff"; x: (s.width - 30) * s.at }
    MouseArea {
        anchors.fill: parent
        preventStealing: true
        function set(x) { var v = Math.round(s.low + Math.max(0, Math.min(1, (x - 15) / (width - 30))) * (100 - s.low)); if (v !== Math.round(s.value)) { s.value = v; s.moved(v) } }
        onPressed: function (m) { set(m.x) }
        onPositionChanged: function (m) { if (pressed) set(m.x) }
    }
}
