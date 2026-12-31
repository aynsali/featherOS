// A Material 3 button: filled for the main action, tonal (ghost) for the rest. It squares off a little while pressed.
import QtQuick
import "."

Tap {
    id: b
    property string label
    property string icon
    property bool ghost: false
    property bool small: false
    implicitHeight: small ? 32 : 40
    implicitWidth: t.implicitWidth + (small ? 28 : 44) + (icon ? 24 : 0)
    ringRadius: height / 2
    Rectangle {
        anchors.fill: parent
        radius: b.pressed ? 10 : height / 2
        color: !b.enabled ? Theme.tint(Theme.text, 0.12) : b.ghost ? Theme.tonal : Theme.accent
        Behavior on radius { NumberAnimation { duration: 120 } }
        Rectangle { anchors.fill: parent; radius: parent.radius; color: b.ghost ? Theme.tonalText : Theme.accentText; opacity: b.pressed ? 0.12 : b.hovered ? 0.08 : 0 }
    }
    Gl { visible: !!b.icon; anchors.right: t.left; anchors.rightMargin: 8; anchors.verticalCenter: parent.verticalCenter; size: 16; name: b.icon || "spark"; color: t.color }
    Label {
        id: t
        anchors.centerIn: parent
        anchors.horizontalCenterOffset: b.icon ? 12 : 0
        text: b.label
        size: b.small ? 13 : 14
        font.weight: Font.Medium
        color: !b.enabled ? Theme.text3 : b.ghost ? Theme.tonalText : Theme.accentText
    }
}
