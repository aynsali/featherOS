import QtQuick
import "."

Tap {
    id: li
    property string icon
    property string title
    property string sub
    property bool on: false
    implicitHeight: 44
    ringRadius: 14
    Rectangle {
        anchors.fill: parent
        radius: 14
        color: li.hovered && li.enabled ? Theme.line : "transparent"
        Behavior on color { ColorAnimation { duration: 120 } }
    }
    Rectangle {
        visible: !!li.icon
        x: 6; anchors.verticalCenter: parent.verticalCenter
        width: 32; height: 32; radius: 11
        color: li.on ? Theme.accent : Theme.s2
        Gl { anchors.centerIn: parent; size: 15; name: li.icon || "spark"; color: li.on ? Theme.accentText : Theme.text }
    }
    Column {
        x: li.icon ? 48 : 10
        width: li.width - x - (li.on ? 30 : 8)
        anchors.verticalCenter: parent.verticalCenter
        Label { width: parent.width; text: li.title; size: 13; font.weight: Font.DemiBold; elide: Text.ElideRight }
        Label { width: parent.width; visible: !!li.sub; text: li.sub; size: 11.5; elide: Text.ElideRight; color: Theme.text2 }
    }
    Gl { visible: li.on; anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter; size: 14; name: "check"; color: Theme.accent }
}
