// The switch used everywhere: a filled track and a plain white knob that slides across. On and off differ in the
// track's colour and the knob's side, in both themes.
import QtQuick
import "."

Rectangle {
    id: sw
    property bool on: false
    property bool pressed: false
    width: 48; height: 28; radius: 14
    color: on ? Theme.ok(Theme.light ? 0.52 : 0.62, 0.17, Theme.primary) : Theme.ok(Theme.light ? 0.82 : 0.44, 0.035, Theme.primary)
    Behavior on color { ColorAnimation { duration: 180 } }
    Rectangle {   // the knob's shadow
        x: knob.x; y: knob.y + 1.5; width: knob.width; height: knob.height; radius: knob.radius
        color: "#40000000"
    }
    Rectangle {
        id: knob
        y: 3; height: 22; radius: 11
        width: sw.pressed ? 26 : 22
        x: sw.on ? sw.width - width - 3 : 3
        color: "#ffffff"
        Behavior on x { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
        Behavior on width { NumberAnimation { duration: 90 } }
    }
}
