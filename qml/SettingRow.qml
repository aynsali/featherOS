// One row of a Section: an icon, a title and a line under it, and whatever belongs at the end.
import QtQuick
import "."

Tap {
    id: row
    property string icon
    property string title
    property string sub
    property bool link: false       // pressing it goes somewhere
    property bool last: false
    property bool picked: false
    default property alias tail: end.data
    width: parent ? parent.width : 0
    implicitHeight: Math.max(sub ? 60 : 52, end.childrenRect.height + 16)
    ringRadius: 18
    Accessible.role: Accessible.Button
    Accessible.name: title
    Rectangle { anchors.fill: parent; anchors.margins: 3; radius: 17; color: row.picked ? Theme.sel : (row.hovered && row.enabled && row.link) ? Theme.tint(Theme.text, 0.07) : "transparent" }
    Gl { id: mark; visible: row.icon !== ""; x: 18; anchors.verticalCenter: parent.verticalCenter; size: 20; name: row.icon || "spark"; color: Theme.text }
    Column {
        x: row.icon ? 54 : 18
        width: row.width - x - end.width - (row.link ? 36 : 18) - 12
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2
        Label { width: parent.width; text: row.title; size: 14; elide: Text.ElideRight }
        Muted { width: parent.width; visible: row.sub !== ""; text: row.sub; size: 12; elide: Text.ElideRight; maximumLineCount: 2 }
    }
    Item { id: end; anchors.right: parent.right; anchors.rightMargin: row.link ? 36 : 16; anchors.verticalCenter: parent.verticalCenter; width: childrenRect.width; height: childrenRect.height }
    Gl { visible: row.link; anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter; size: 14; name: "chev"; color: Theme.text2 }
    Rectangle { visible: !row.last; x: 18; width: parent.width - 36; anchors.bottom: parent.bottom; height: 1; color: Theme.line }
}
