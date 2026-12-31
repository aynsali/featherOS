// The level shown when a volume or brightness key is pressed.
import QtQuick
import "."

Rectangle {
    color: Theme.s2
    radius: height / 2
    border.width: 1
    border.color: Theme.line
    Gl { x: 20; anchors.verticalCenter: parent.verticalCenter; size: 20; name: M.osdKind === "sound" ? "vol" : "sun" }
    Rectangle {
        x: 54; anchors.verticalCenter: parent.verticalCenter
        width: parent.width - 54 - 62; height: 8; radius: 4
        color: Theme.s3
        Rectangle { height: 8; radius: 4; color: Theme.accent; width: parent.width * Math.max(0, M.osdLevel) / 100 }
    }
    Label { anchors.right: parent.right; anchors.rightMargin: 20; anchors.verticalCenter: parent.verticalCenter; text: M.osdLevel < 0 ? "–" : M.osdLevel + "%"; size: 13; font.weight: Font.Medium }
}
