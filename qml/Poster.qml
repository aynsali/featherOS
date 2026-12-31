import QtQuick
import "."

Rectangle {
    id: p
    property string title
    property string sub
    property string lead
    property string tail
    property var cost: null
    property string plain
    property string action
    property bool able: true
    property string foot
    default property alias art: artBox.data
    signal pressed()
    height: col.height + 28
    radius: 22
    color: Theme.s1
    Column {
        id: col
        x: 14; y: 14
        width: parent.width - 28
        spacing: 6
        Rectangle { id: artBox; width: parent.width; height: 86; radius: 16; color: Theme.s2 }
        Label { width: parent.width; text: p.title; font.weight: Font.Bold; wrapMode: Text.Wrap }
        Muted { width: parent.width; text: p.sub; size: 13 }
        Row {
            spacing: 4
            height: 20
            Label { visible: !!p.lead; text: p.lead; size: 13; anchors.verticalCenter: parent.verticalCenter }
            Price { visible: p.cost !== null; cost: p.cost || ({}); anchors.verticalCenter: parent.verticalCenter }
            Label { visible: !!(p.tail || p.plain); text: p.tail || p.plain; size: 13; anchors.verticalCenter: parent.verticalCenter }
        }
        Cta { small: true; label: p.action; enabled: p.able; onClicked: p.pressed() }
        Muted { visible: !!p.foot; width: parent.width; text: p.foot; size: 12 }
    }
}
