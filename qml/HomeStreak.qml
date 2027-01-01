// Days in a row, round.
import QtQuick
import "."

HomePiece {
    id: hs
    radius: Math.min(width, height) / 2
    says: S.streak + " days in a row"
    onClicked: sh.open("rewards", "profile")
    Column {
        anchors.centerIn: parent; spacing: 0
        StreakFlame { anchors.horizontalCenter: parent.horizontalCenter; width: Math.round(Math.min(hs.width, hs.height) * 0.36); height: Math.round(width * 1.09); days: S.streak; lit: !!S.streak_today
            onLitChanged: if (lit) pop() }
        Label { anchors.horizontalCenter: parent.horizontalCenter; text: S.streak; size: Reward.text.bigNumber; font.weight: Font.Bold; color: Reward.surface.text }
        Label { anchors.horizontalCenter: parent.horizontalCenter; text: S.streak === 1 ? "day" : "days"; size: 12; color: Reward.surface.text2 }
    }
}
