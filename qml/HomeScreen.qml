// Screen time left, round.
import QtQuick
import "."

HomePiece {
    id: ht
    radius: Math.min(width, height) / 2
    readonly property int remain: Math.max(0, S.limit - Math.floor(S.used / 60) * 60)
    says: "Screen time left"
    onClicked: sh.open("screentime")
    Ring {
        anchors.centerIn: parent
        width: Math.min(ht.width, ht.height) - 24; height: width; thick: Reward.progress.ring; radius_: width / 2 - thick / 2 - 1
        colour: ht.remain < 900 ? Reward.quest.bar : Reward.token.bar
        value: ht.remain / Math.max(1, S.limit)
    }
    Column {
        anchors.centerIn: parent
        Label { anchors.horizontalCenter: parent.horizontalCenter; size: Reward.text.statNumber; font.weight: Font.Bold; color: Reward.surface.text
            text: ht.remain >= 3600 ? Math.floor(ht.remain / 3600) + " h " + Math.floor(ht.remain % 3600 / 60) : Math.floor(ht.remain / 60) + " min" }
        Label { anchors.horizontalCenter: parent.horizontalCenter; text: "left today"; size: 12; color: Reward.surface.text2 }
    }
}
