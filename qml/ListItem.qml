// A row in a list: its mark in a circle, a title and a line under it.
import QtQuick
import "."

Tap {
    id: li
    property string icon
    property string title
    property string sub
    property bool on: false
    implicitHeight: 48
    ringRadius: 16
    Rectangle {
        anchors.fill: parent
        radius: 16
        color: li.on ? Theme.tonal : li.hovered && li.enabled ? Theme.tint(Theme.text, 0.08) : "transparent"
    }
    Rectangle {
        visible: !!li.icon
        x: 8; anchors.verticalCenter: parent.verticalCenter
        width: 32; height: 32; radius: 16
        color: li.on ? Theme.accent : Theme.s3
        Gl { anchors.centerIn: parent; size: 16; name: li.icon || "spark"; color: li.on ? Theme.accentText : Theme.text }
    }
    Column {
        x: li.icon ? 52 : 12
        width: li.width - x - (li.on ? 34 : 8)
        anchors.verticalCenter: parent.verticalCenter
        Label { width: parent.width; text: li.title; size: 14; font.weight: Font.Medium; elide: Text.ElideRight; color: li.on ? Theme.tonalText : Theme.text }
        Label { width: parent.width; visible: !!li.sub; text: li.sub; size: 12; elide: Text.ElideRight; color: li.on ? Theme.tonalText : Theme.text2 }
    }
    Gl { visible: li.on; anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter; size: 16; name: "check"; color: Theme.tonalText }
}
