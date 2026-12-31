import QtQuick
import "."

Tap {
    id: row
    property int number
    property string title
    property string sub
    property string word
    property bool done: false
    property int stars: -1
    property var cost: null
    width: parent ? parent.width : 0
    height: Math.max(64, mid.height + 24)
    opacity: enabled || done ? 1 : 0.45
    ringRadius: 20
    Rectangle { anchors.fill: parent; radius: 20; color: row.hovered && row.enabled ? Qt.lighter(Theme.s1, 1.2) : Theme.s1 }
    Rectangle {
        x: 14; anchors.verticalCenter: parent.verticalCenter
        width: 34; height: 34; radius: 17; color: row.done ? Theme.accent : Theme.s2
        Label { anchors.centerIn: parent; text: row.number; font.weight: Font.Bold; color: row.done ? Theme.accentText : Theme.text }
    }
    Column {
        id: mid
        x: 60
        width: row.width - x - end.width - 26
        anchors.verticalCenter: parent.verticalCenter
        Label { width: parent.width; text: row.title; font.weight: Font.Bold; elide: Text.ElideRight }
        Muted { width: parent.width; text: row.sub }
    }
    Row {
        id: end
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        spacing: 12
        Pips { visible: row.stars >= 0; count: Math.max(0, row.stars); anchors.verticalCenter: parent.verticalCenter }
        Price { visible: row.cost !== null; cost: row.cost || ({}); anchors.verticalCenter: parent.verticalCenter }
        Muted { text: row.word; wrapMode: Text.NoWrap; anchors.verticalCenter: parent.verticalCenter }
    }
}
