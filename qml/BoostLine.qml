// The 2x boost: a bar that fills with real study, then a countdown while everything earned is doubled.
import QtQuick
import "."

Rectangle {
    id: line
    readonly property var b: (S.journey || {}).boost || ({on: false, left: 0, progress: 0, need: 900, given: 0, per_day: 3})
    readonly property bool live: b.left > 0
    readonly property bool spent: !live && b.given >= b.per_day
    readonly property bool big: height >= 118
    readonly property bool huge: height >= 196
    readonly property real part: live ? b.left / 600 : spent ? 1 : b.progress / Math.max(1, b.need)
    readonly property string words: live ? "Double XP and coins · " + Math.floor(b.left / 60) + ":" + ("0" + b.left % 60).slice(-2) + " left"
        : spent ? "All of today's boosts are used" : "2x boost in " + Math.max(1, Math.ceil((b.need - b.progress) / 60)) + " min of study"
    visible: b.on === true
    height: 58; radius: 18
    color: live ? Reward.boost.tint : Theme.s3
    border.width: live ? 2 : 0; border.color: Reward.boost.line
    Rectangle {
        id: coin
        x: line.big ? 16 : 10; y: line.big ? 16 : (parent.height - height) / 2
        width: line.big ? 52 : 38; height: width; radius: width / 2
        color: line.live ? Reward.boost.fill : Theme.tonal
        Label { anchors.centerIn: parent; text: "2x"; size: line.big ? 20 : 15; font.weight: Font.Bold; color: line.live ? Reward.boost.onFill : Theme.tonalText }
        SequentialAnimation on scale {
            running: line.live && line.visible; loops: 4
            NumberAnimation { to: 1.14; duration: 220; easing.type: Easing.OutQuad }
            NumberAnimation { to: 1; duration: 220; easing.type: Easing.InQuad }
            PauseAnimation { duration: 600 }
        }
    }
    Label {   // the count, large
        visible: line.big
        x: line.huge && line.live ? 16 : 80
        y: line.huge && line.live ? (parent.height - height) / 2 : coin.y + (coin.height - height) / 2
        width: parent.width - x - 16; horizontalAlignment: line.huge && line.live ? Text.AlignHCenter : Text.AlignLeft
        size: line.live ? (line.huge ? 66 : 30) : 16; font.weight: Font.Bold; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight
        color: line.live ? Reward.boost.onTint : Theme.text
        text: line.live ? Math.floor(line.b.left / 60) + ":" + ("0" + line.b.left % 60).slice(-2) : line.words
    }
    Label {
        visible: line.big
        x: 16; y: parent.height - height - 34; width: parent.width - 32; elide: Text.ElideRight; wrapMode: Text.NoWrap; size: 12
        color: line.live ? Reward.boost.onTint : Theme.text2
        text: line.live ? "Double XP and coins" : "Used today: " + line.b.given + " of " + line.b.per_day
    }
    Label {
        visible: !line.big
        x: 58; y: parent.height / 2 - 18; width: parent.width - x - 14; elide: Text.ElideRight; wrapMode: Text.NoWrap; size: 13; font.weight: Font.DemiBold
        color: line.live ? Reward.boost.onTint : Theme.text
        text: line.words
    }
    Rectangle {
        x: line.big ? 16 : 58; y: line.big ? parent.height - 24 : parent.height / 2 + 7
        width: parent.width - x - (line.big ? 16 : 14); height: line.big ? 9 : 7; radius: height / 2; color: line.live ? Theme.tint(Reward.boost.bar, 0.25) : Theme.line2
        Rectangle {
            width: parent.width * Math.max(0, Math.min(1, line.part)); height: parent.height; radius: height / 2
            color: line.live ? Reward.boost.bar : Theme.accent
            Behavior on width { NumberAnimation { duration: 500 } }
        }
    }
}
