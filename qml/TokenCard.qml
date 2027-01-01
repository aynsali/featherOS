// A screen time or game pass, shaped as a ticket.
import QtQuick
import "."

Rectangle {
    id: tc
    property int minutes: 15
    property string kind: "screen"
    property string note: ""
    signal use()
    readonly property var c: Reward.token
    width: 190; height: 176
    radius: Reward.shape.card
    color: c.tint
    border.width: 1; border.color: Theme.tint(c.line, 0.5)
    Label { x: 16; y: 10; text: tc.minutes; size: Reward.text.bigNumber; font.weight: Font.Bold; color: tc.c.onTint }
    Label { x: 16; y: 60; text: "minutes of " + (tc.kind === "game" ? "games" : "screen"); size: 12; color: tc.c.onTint }
    Rectangle {
        anchors.right: parent.right; anchors.rightMargin: 14; y: 16; width: 44; height: 44; radius: 16; color: tc.c.fill
        Gl { anchors.centerIn: parent; size: 24; name: tc.kind === "game" ? "play-fill" : "clock"; color: tc.c.onFill }
    }
    Row {   // the tear line of a ticket
        x: 14; y: 88; spacing: 5
        Repeater { model: Math.floor((tc.width - 28) / 11); Rectangle { width: 6; height: 2; radius: 1; color: Theme.tint(tc.c.onTint, 0.35) } }
    }
    Label { x: 16; y: 98; width: parent.width - 32; text: tc.note; size: 11; color: tc.c.onTint; elide: Text.ElideRight; wrapMode: Text.NoWrap }
    Tap {
        x: 14; anchors.bottom: parent.bottom; anchors.bottomMargin: 12; width: parent.width - 28; height: 40; ringRadius: 20
        Accessible.name: "Use"
        onClicked: tc.use()
        Rectangle { anchors.fill: parent; radius: 20; color: tc.c.fill; border.width: 1; border.color: tc.c.line }
        Label { anchors.centerIn: parent; text: "Use"; size: 14; font.weight: Font.Bold; color: tc.c.onFill }
    }
}
