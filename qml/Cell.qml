// One row of a Group: a coloured icon tile, a title, and on the right a value or a chevron.
import QtQuick
import "."

Tap {
    id: cell
    property string icon
    property color tile: Theme.text3
    property string title
    property string sub
    property string value
    property bool chevron: false
    property bool selected: false
    property bool last: false
    implicitHeight: sub ? 54 : 44
    ringRadius: 12
    Rectangle { anchors.fill: parent; anchors.margins: 3; radius: 11; color: cell.selected ? Theme.tint(Theme.accent, Theme.light ? 0.14 : 0.2) : cell.hovered && cell.enabled ? Theme.line : "transparent" }
    Rectangle {
        visible: cell.icon !== ""
        x: 12; anchors.verticalCenter: parent.verticalCenter
        width: 28; height: 28; radius: 7
        color: cell.tile
        Gl { anchors.centerIn: parent; size: 16; name: cell.icon || "spark"; color: "#ffffff" }
    }
    Column {
        id: words
        x: cell.icon ? 52 : 16
        width: cell.width - x - (cell.value ? Math.min(amount.implicitWidth, cell.width * 0.5) + 24 : cell.chevron ? 32 : 12)
        anchors.verticalCenter: parent.verticalCenter
        Label { width: parent.width; text: cell.title; size: 14; font.weight: cell.selected ? Font.DemiBold : Font.Medium; elide: Text.ElideRight }
        Muted { width: parent.width; visible: cell.sub !== ""; text: cell.sub; size: 12; elide: Text.ElideRight; wrapMode: Text.NoWrap }
    }
    Muted { id: amount; visible: cell.value !== ""; text: cell.value; size: 13; wrapMode: Text.NoWrap; elide: Text.ElideRight; horizontalAlignment: Text.AlignRight; width: Math.min(implicitWidth, cell.width * 0.5); x: cell.width - width - 14; anchors.verticalCenter: parent.verticalCenter }
    Gl { visible: cell.chevron; x: cell.width - 26; anchors.verticalCenter: parent.verticalCenter; size: 13; name: "chev"; color: Theme.text3 }
    Rectangle { visible: !cell.last; x: words.x; anchors.bottom: parent.bottom; width: parent.width - x; height: 1; color: Theme.line }
}
