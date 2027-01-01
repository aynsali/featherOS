// A small menu at the pointer: right click, or a button that opens choices.
import QtQuick
import "."

Item {
    id: menu
    anchors.fill: parent
    visible: false
    z: 100
    property var items: []      // {id, icon, label, off, tick}; {id: "-"} draws a line
    property real atX: 0
    property real atY: 0
    signal picked(string id)
    function show(x, y, list) { items = list; atX = x; atY = y; visible = true; forceActiveFocus() }
    function hide() { visible = false }
    Keys.onEscapePressed: hide()
    MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; hoverEnabled: true; onPressed: menu.hide(); onWheel: menu.hide() }
    Rectangle {
        x: Math.round(Math.max(8, Math.min(menu.atX, menu.width - width - 8)))
        y: Math.round(Math.max(8, Math.min(menu.atY, menu.height - height - 8)))
        width: 220
        height: col.height + 12
        radius: 18
        color: Theme.s3
        border.width: 1
        border.color: Theme.line
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons }
        Column {
            id: col
            y: 6
            width: parent.width
            Repeater {
                model: menu.items
                Item {
                    width: col.width
                    height: modelData.id === "-" ? 9 : 38
                    Rectangle { visible: modelData.id === "-"; y: 4; x: 12; width: parent.width - 24; height: 1; color: Theme.line2 }
                    Tap {
                        visible: modelData.id !== "-"
                        anchors.fill: parent
                        enabled: !modelData.off
                        ringRadius: 12
                        Accessible.name: modelData.label || ""
                        onClicked: { menu.hide(); menu.picked(modelData.id) }
                        Rectangle { anchors.fill: parent; anchors.leftMargin: 6; anchors.rightMargin: 6; radius: 12; color: parent.hovered && parent.enabled ? Theme.tint(Theme.text, 0.1) : "transparent" }
                        Gl { x: 18; anchors.verticalCenter: parent.verticalCenter; size: 17; visible: !!modelData.icon; name: modelData.icon || "spark"; color: modelData.off ? Theme.text3 : Theme.text }
                        Label { x: 46; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 76; text: modelData.label || ""; size: 13; elide: Text.ElideRight; color: modelData.off ? Theme.text3 : Theme.text }
                        Gl { visible: !!modelData.tick; anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; size: 15; name: "check"; color: Theme.accent }
                    }
                }
            }
        }
    }
}
