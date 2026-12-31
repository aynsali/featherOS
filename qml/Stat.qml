import QtQuick
import "."

Tap {
    id: s
    property string app
    property string title
    property string sub
    default property alias icon: slot.data
    enabled: !!app
    implicitWidth: row.width + 32
    implicitHeight: 52
    ringRadius: 26
    onClicked: sh.open(app)
    Card { glass: true; anchors.fill: parent; radius: 26 }
    Row {
        id: row
        x: 14
        anchors.verticalCenter: parent.verticalCenter
        spacing: 10
        Item { id: slot; visible: children.length > 0; width: childrenRect.width; height: childrenRect.height; anchors.verticalCenter: parent.verticalCenter }
        Column {
            visible: !!s.title
            anchors.verticalCenter: parent.verticalCenter
            Label { text: s.title; size: 17; font.weight: Font.Bold }
            Muted { text: s.sub; size: 11; wrapMode: Text.NoWrap }
        }
    }
}
