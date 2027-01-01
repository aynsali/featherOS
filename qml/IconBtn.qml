// A round icon button. Its name is read out and shown when the pointer rests on it.
import QtQuick
import "."

Tap {
    id: b
    property string icon
    property string name
    property bool on: false
    property bool filled: false
    property color ink: on ? Theme.accentText : Theme.text
    property int size: 40
    width: size
    height: size
    ringRadius: Math.round(size * 0.36)
    dip: pressed ? 0.92 : 1
    Accessible.role: Accessible.Button
    Accessible.name: name
    Rectangle {
        anchors.fill: parent
        radius: b.pressed ? 10 : Math.round(height * 0.36)
        Behavior on radius { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }
        color: b.on ? Theme.accent : b.filled ? Theme.tonal : "transparent"
        Rectangle { anchors.fill: parent; radius: parent.radius; color: b.ink; opacity: b.pressed ? 0.14 : b.hovered && b.enabled ? 0.09 : 0 }
    }
    Gl { anchors.centerIn: parent; size: Math.round(b.size * 0.5); name: b.icon || "spark"; color: b.enabled ? b.ink : Theme.text3 }
    Timer { id: wait; interval: 700; running: b.hovered && b.name !== "" }
    Rectangle {
        visible: b.hovered && !wait.running && b.name !== ""
        z: 50
        anchors.top: parent.bottom; anchors.topMargin: 4
        x: Math.round((b.width - width) / 2)
        width: tip.implicitWidth + 16; height: 24; radius: 8
        color: Theme.text
        Label { id: tip; anchors.centerIn: parent; text: b.name; size: 11; color: Theme.s1 }
    }
}
