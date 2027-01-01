// One quest: what to do, how far, and what it pays.
import QtQuick
import "."

Rectangle {
    id: q
    property string title: ""
    property int have: 0
    property int need: 1
    property string reward: ""
    readonly property bool done: have >= need
    readonly property var c: done ? Reward.done : Reward.quest
    implicitHeight: Reward.size.row + 8
    height: implicitHeight
    radius: Reward.shape.row
    color: c.tint
    Rectangle {
        x: 12; anchors.verticalCenter: parent.verticalCenter; width: 36; height: 36; radius: 13; color: q.c.fill
        Gl { anchors.centerIn: parent; size: 20; name: q.done ? "check" : "target"; color: q.c.onFill }
    }
    Column {
        x: 60; anchors.verticalCenter: parent.verticalCenter; width: parent.width - x - 112; spacing: 6
        Label { width: parent.width; text: q.title; size: 14; font.weight: Font.DemiBold; color: q.c.onTint; elide: Text.ElideRight; wrapMode: Text.NoWrap }
        RewardBar { width: parent.width; meaning: q.done ? "done" : "quest"; value: q.have / Math.max(1, q.need); thick: Reward.progress.barSmall; track: Theme.tint(q.c.onTint, 0.18) }
    }
    Column {
        anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter; spacing: 3
        Label { anchors.right: parent.right; text: q.done ? "Done" : q.have + " / " + q.need; size: 13; font.weight: Font.Bold; color: q.c.onTint }
        Rectangle {
            visible: q.reward !== ""
            anchors.right: parent.right; width: pay.implicitWidth + 16; height: 20; radius: 10; color: Reward.coin.fill
            Label { id: pay; anchors.centerIn: parent; text: q.reward; size: 11; font.weight: Font.Bold; color: Reward.coin.onFill }
        }
    }
}
