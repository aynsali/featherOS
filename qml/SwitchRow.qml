// A setting that is on or off, with Material 3's switch.
import QtQuick
import "."

Tap {
    id: row
    property string label
    property string hint
    property bool on: false
    height: 60
    ringRadius: 16
    Rectangle { anchors.fill: parent; radius: 16; color: Theme.s2 }
    Column {
        x: 16; anchors.verticalCenter: parent.verticalCenter
        width: parent.width - 92
        spacing: 1
        Label { width: parent.width; text: row.label; size: 14; font.weight: Font.Medium; elide: Text.ElideRight }
        Muted { width: parent.width; text: row.hint; size: 12; elide: Text.ElideRight; wrapMode: Text.NoWrap }
    }
    Rectangle {
        anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter
        width: 52; height: 32; radius: 16
        color: row.on ? Theme.accent : Theme.s3
        border.width: 2
        border.color: row.on ? Theme.accent : Theme.text3
        Rectangle {
            readonly property int d: row.pressed ? 28 : row.on ? 24 : 16
            anchors.verticalCenter: parent.verticalCenter
            x: row.on ? parent.width - 4 - 12 - d / 2 : 4 + 12 - d / 2
            width: d; height: d; radius: d / 2
            color: row.on ? Theme.accentText : Theme.text3
            Behavior on x { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
            Gl { visible: row.on; anchors.centerIn: parent; size: 14; name: "check"; color: Theme.accent }
        }
    }
}
