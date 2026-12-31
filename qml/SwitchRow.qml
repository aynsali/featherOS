// A setting that is on or off.
import QtQuick
import "."

Tap {
    id: row
    property string label
    property string hint
    property bool on: false
    height: 58
    ringRadius: 18
    Rectangle { anchors.fill: parent; radius: 18; color: Theme.light ? Theme.s1 : Theme.s2; border.color: Theme.line }
    Column {
        x: 14; anchors.verticalCenter: parent.verticalCenter
        spacing: 2
        Label { text: row.label; size: 14; font.weight: Font.DemiBold }
        Muted { text: row.hint; size: 12; wrapMode: Text.NoWrap }
    }
    Rectangle {
        anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter
        width: 44; height: 26; radius: 13
        color: row.on ? Theme.accent : Theme.line2
        Behavior on color { ColorAnimation { duration: 200 } }
        Rectangle {
            x: row.on ? 21 : 3; y: 3; width: 20; height: 20; radius: 10
            color: row.on ? Theme.accentText : Theme.light ? "#ffffff" : Theme.text
            Behavior on x { NumberAnimation { duration: 240; easing.type: Easing.OutBack } }
        }
    }
}
