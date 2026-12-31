import QtQuick
import "."

Tap {
    id: li
    property string icon
    property string title
    property string sub
    property bool on: false
    implicitHeight: sub ? 54 : 40
    ringRadius: 18
    Rectangle {
        anchors.fill: parent
        radius: 18
        color: li.on ? Theme.accent : li.hovered && li.enabled ? (Theme.light ? Theme.s2 : Qt.lighter(Theme.s1, 1.3)) : Theme.s1
        Behavior on color { ColorAnimation { duration: 120 } }
    }
    Gl { id: g; visible: !!li.icon; x: 12; anchors.verticalCenter: parent.verticalCenter; name: li.icon || "spark"; color: li.on ? Theme.accentText : Theme.text }
    Column {
        x: li.icon ? 42 : 14
        width: li.width - x - 12
        anchors.verticalCenter: parent.verticalCenter
        Label { width: parent.width; text: li.title; size: 14; font.weight: Font.DemiBold; elide: Text.ElideRight; color: li.on ? Theme.accentText : Theme.text }
        Label { width: parent.width; visible: !!li.sub; text: li.sub; size: 12; elide: Text.ElideRight; color: li.on ? Theme.accentText : Theme.text2 }
    }
}
