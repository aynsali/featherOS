// Material's slider: a thick track with a thin handle standing in the gap. The mark for what it sets sits inside.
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
    readonly property real x0: 44 + at * (width - 50 - 44)      // the handle's middle
    Rectangle { y: 4; height: 32; width: s.x0 - 6; radius: 10; color: Theme.accent }
    Rectangle { y: 4; height: 32; x: s.x0 + 6; width: Math.max(0, s.width - x); radius: 10; color: Theme.s3 }
    Rectangle { x: s.x0 - 2; width: 4; height: 40; radius: 2; color: Theme.accent }
    Gl { visible: !!s.icon; x: 12; anchors.verticalCenter: parent.verticalCenter; size: 18; name: s.icon || "spark"; color: Theme.accentText }
    Label { visible: area.pressed; x: s.at > 0.8 ? 12 + 26 : s.width - width - 12; anchors.verticalCenter: parent.verticalCenter; text: Math.round(s.value) + "%"; size: 12; font.weight: Font.Medium; color: s.at > 0.8 ? Theme.accentText : Theme.text2 }
    MouseArea {
        id: area
        anchors.fill: parent
        preventStealing: true
        function set(x) { var v = Math.round(s.low + Math.max(0, Math.min(1, (x - 44) / (width - 94))) * (100 - s.low)); if (v !== Math.round(s.value)) { s.value = v; s.moved(v) } }
        onPressed: function (m) { set(m.x) }
        onPositionChanged: function (m) { if (pressed) set(m.x) }
    }
}
