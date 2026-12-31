import QtQuick
import "."

Rectangle {
    id: n
    property string icon
    property bool coin: false
    property string title
    property string sub
    property string button
    signal pressed()
    width: parent ? parent.width : 0
    height: Math.max(text.height + 20, button ? 54 : 44)
    radius: 18
    color: Theme.s1
    Gl { visible: !n.coin; x: 14; anchors.verticalCenter: parent.verticalCenter; name: n.icon || "bell" }
    Coin { visible: n.coin; x: 12; anchors.verticalCenter: parent.verticalCenter; kind: "g"; size: 26 }
    Column {
        id: text
        x: 46
        width: parent.width - x - (n.button ? 90 : 14)
        anchors.verticalCenter: parent.verticalCenter
        Label { width: parent.width; text: n.title; wrapMode: Text.Wrap; size: 14 }
        Label { visible: !!n.sub; text: n.sub; size: 11; color: Theme.text3 }
    }
    Cta { visible: !!n.button; small: true; label: n.button; anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter; onClicked: n.pressed() }
}
