// While a boost runs it takes the quests' place.
import QtQuick
import "."

HomePiece {
    id: hb
    readonly property var b: (S.journey || {}).boost || ({left: 0})
    color: Reward.boost.tint
    border.width: 2; border.color: Reward.boost.line
    says: "Double XP and coins"
    onClicked: sh.open("learn")
    Rectangle {
        x: 22; anchors.verticalCenter: parent.verticalCenter; width: 64; height: 64; radius: 32; color: Reward.boost.fill
        Label { anchors.centerIn: parent; text: "2x"; size: 24; font.weight: Font.Bold; color: Reward.boost.onFill }
    }
    Column {
        x: 106; anchors.verticalCenter: parent.verticalCenter; width: parent.width - x - 16
        Label { text: Math.floor(hb.b.left / 60) + ":" + ("0" + hb.b.left % 60).slice(-2); size: Reward.text.bigNumber; font.weight: Font.Bold; color: Reward.boost.onTint }
        Label { width: parent.width; text: "Double XP and coins"; size: 13; color: Reward.boost.onTint; elide: Text.ElideRight; wrapMode: Text.NoWrap }
    }
}
