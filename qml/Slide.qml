// The slider: one thick rounded track, filled up to a white knob. The mark for what it sets sits inside the fill.
import QtQuick
import "."

Item {
    id: s
    property real value: 0
    property real low: 0
    property string icon: ""
    signal moved(int v)
    height: 40
    readonly property real at: Math.max(0, Math.min(1, (value - low) / (100 - low)))
    readonly property real x0: 58 + at * (width - 58 - 20)      // the knob's middle
    Rectangle { y: 3; width: s.width; height: 34; radius: 17; color: Theme.s3; border.width: 1; border.color: Theme.line }
    Rectangle {
        y: 3; height: 34; radius: 17; width: s.x0 + 17
        color: Theme.ok(Theme.light ? 0.52 : 0.62, 0.17, Theme.primary)
    }
    Gl { visible: !!s.icon; x: 13; anchors.verticalCenter: parent.verticalCenter; size: 18; name: s.icon || "spark"; color: "#ffffff" }
    Label { visible: area.pressed; x: s.at > 0.7 ? 40 : s.width - width - 14; anchors.verticalCenter: parent.verticalCenter; text: Math.round(s.value) + "%"; size: 12; font.weight: Font.DemiBold; color: s.at > 0.7 ? "#ffffff" : Theme.text }
    Rectangle { x: s.x0 - width / 2; y: 8; width: area.pressed ? 28 : 26; height: width; radius: width / 2; color: "#40000000" }
    Rectangle { x: s.x0 - width / 2; y: 20 - height / 2; width: area.pressed ? 28 : 26; height: width; radius: width / 2; color: "#ffffff" }
    MouseArea {
        id: area
        anchors.fill: parent
        preventStealing: true
        function set(x) { var v = Math.round(s.low + Math.max(0, Math.min(1, (x - 58) / (width - 78))) * (100 - s.low)); if (v !== Math.round(s.value)) { s.value = v; s.moved(v) } }
        onPressed: function (m) { set(m.x) }
        onPositionChanged: function (m) { if (pressed) set(m.x) }
    }
}
