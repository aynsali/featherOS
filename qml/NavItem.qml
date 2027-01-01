// One place in an app's side list: an icon, its name, and a filled pill when it is the one shown.
import QtQuick
import "."

Tap {
    id: n
    property string icon
    property string label
    property string count
    property bool on: false
    width: parent ? parent.width : 200
    height: 42
    ringRadius: 21
    Accessible.role: Accessible.Button
    Accessible.name: label
    Rectangle { anchors.fill: parent; radius: 21; color: n.on ? Theme.sel : n.hovered ? Theme.tint(Theme.text, 0.07) : "transparent" }
    Gl { x: 14; anchors.verticalCenter: parent.verticalCenter; size: 19; name: n.icon || "spark"; color: n.on ? Theme.text : Theme.text2 }
    Label { x: 46; anchors.verticalCenter: parent.verticalCenter; width: n.width - 46 - (n.count ? 40 : 10); text: n.label; size: 13; elide: Text.ElideRight; color: n.on ? Theme.text : Theme.text2; font.weight: n.on ? Font.Medium : Font.Normal }
    Label { visible: n.count !== ""; anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter; text: n.count; size: 12; color: n.on ? Theme.text : Theme.accent }
}
