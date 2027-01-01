// A gift that has not been opened takes the streak's place.
import QtQuick
import "."

HomePiece {
    id: hf
    radius: Math.min(width, height) / 2
    color: Reward.coin.tint
    border.width: 2; border.color: Reward.coin.line
    says: "Open the gift from your parent"
    onClicked: sh.open("rewards", "tokens")
    Column {
        anchors.centerIn: parent; spacing: 6
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter; width: 60; height: 60; radius: 30; color: Reward.coin.fill
            Gl { anchors.centerIn: parent; size: 32; name: "gift"; color: Reward.coin.onFill }
        }
        Label { anchors.horizontalCenter: parent.horizontalCenter; text: "A gift"; size: 15; font.weight: Font.Bold; color: Reward.coin.onTint }
    }
}
