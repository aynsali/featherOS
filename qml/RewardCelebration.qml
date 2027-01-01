// The moment something is won.
import QtQuick
import "."

Rectangle {
    id: cel
    property string material: "gold"
    property string title: ""
    property string line: ""
    property int coins: 0
    radius: Reward.shape.hero
    color: Reward.coin.tint
    border.width: 2; border.color: Reward.coin.line
    Column {
        anchors.centerIn: parent; width: parent.width - 32; spacing: 8
        Item {
            width: parent.width; height: 130
            Repeater {
                model: 12
                Item {
                    anchors.centerIn: parent; rotation: index * 30
                    Rectangle { x: -3; y: -66; width: 6; height: index % 2 ? 14 : 22; radius: 3; color: Theme.tint(Reward.coin.bar, 0.55) }
                }
            }
            BadgeFrame { id: won; anchors.centerIn: parent; material: cel.material; size: 104; steps: 3 }
        }
        Label { width: parent.width; horizontalAlignment: Text.AlignHCenter; text: cel.title; size: Reward.text.title + 3; font.weight: Font.Bold; color: Reward.coin.onTint; wrapMode: Text.Wrap }
        Label { width: parent.width; horizontalAlignment: Text.AlignHCenter; text: cel.line; size: 13; color: Reward.coin.onTint; wrapMode: Text.Wrap }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter; spacing: 6; visible: cel.coins > 0
            Coin { kind: "g"; size: 26 }
            Label { anchors.verticalCenter: parent.verticalCenter; text: "+" + cel.coins; size: 18; font.weight: Font.Bold; color: Reward.coin.onTint }
        }
    }
    Component.onCompleted: won.shine()
}
