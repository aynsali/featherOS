// The rounded panel an app's content sits on: a title row with actions, a hairline, and the content below.
import QtQuick
import "."

Rectangle {
    id: pane
    property string title
    property string sub
    property bool back: false
    property bool ruled: true
    property alias actions: acts.data
    default property alias content: body.data
    property int pad: 20
    signal wentBack()
    radius: 20
    color: Theme.s2
    Item {
        id: head
        width: parent.width
        height: pane.title !== "" || pane.back || acts.children.length ? 64 : 0
        visible: height > 0
        IconBtn { id: arrow; visible: pane.back; x: 10; anchors.verticalCenter: parent.verticalCenter; icon: "back"; name: "Back"; onClicked: pane.wentBack() }
        Column {
            x: pane.back ? 58 : pane.pad
            width: parent.width - x - acts.width - 24
            anchors.verticalCenter: parent.verticalCenter
            Label { width: parent.width; text: pane.title; size: 20; elide: Text.ElideRight }
            Muted { width: parent.width; visible: pane.sub !== ""; text: pane.sub; size: 12; elide: Text.ElideRight; maximumLineCount: 1 }
        }
        Row { id: acts; anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter; spacing: 6 }
        Rectangle { visible: pane.ruled; anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.line }
    }
    Item { id: body; y: head.height; width: parent.width; height: parent.height - y; clip: true }
}
