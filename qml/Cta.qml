// The buttons: one flat, confident fill for the main action and a quiet tinted one (ghost) for the rest. The
// character is in the shape: softly squared at rest, rounding into a pill under the pointer, tightening while
// pressed, then springing back.
import QtQuick
import "."

Tap {
    id: b
    property string label
    property string icon
    property bool ghost: false
    property bool small: false
    readonly property color ink: !b.enabled ? Theme.text3 : b.ghost ? Theme.tonalText : Theme.accentText
    implicitHeight: small ? 34 : 44
    // from the words themselves, not from the row, which is narrowed to fit the button
    implicitWidth: words.implicitWidth + (icon ? (small ? 23 : 26) : 0) + (small ? 30 : 46)
    ringRadius: body.radius
    dip: pressed ? 0.95 : 1
    Accessible.role: Accessible.Button
    Accessible.name: label

    Rectangle {
        id: body
        anchors.fill: parent
        radius: b.pressed ? 9 : b.hovered ? height / 2 : Math.round(height * 0.36)
        Behavior on radius { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
        color: !b.enabled ? Theme.tint(Theme.text, 0.1) : b.ghost ? Theme.tonal : Theme.accent
        Rectangle { anchors.fill: parent; radius: parent.radius; color: b.ink; opacity: b.pressed ? 0.14 : b.hovered && b.enabled ? 0.08 : 0 }
    }
    Row {
        id: row
        anchors.centerIn: parent
        spacing: 8
        Gl {
            visible: !!b.icon; anchors.verticalCenter: parent.verticalCenter
            size: b.small ? 15 : 18
            name: b.icon === "play" ? "play-fill" : b.icon || "spark"; color: b.ink
        }
        Label {
            id: words
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(implicitWidth, Math.max(20, b.width - 24 - (b.icon ? 26 : 0)))
            elide: Text.ElideRight
            text: b.label
            size: b.small ? 13 : 15
            font.weight: Font.DemiBold
            color: b.ink
        }
    }
}
