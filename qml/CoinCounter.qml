// A coin total that counts up when it grows.
import QtQuick
import "."

Rectangle {
    id: cc
    property string kind: "g"
    property int value: 0
    property real shown: value
    Behavior on shown { enabled: !Reward.calm; NumberAnimation { duration: Reward.motion.celebrate; easing.type: Easing.OutCubic } }
    property int last: -1
    onValueChanged: { if (last >= 0 && value > last && !Reward.calm) bump.restart(); last = value }
    Component.onCompleted: last = value
    SequentialAnimation {
        id: bump
        PauseAnimation { duration: 600 }   // while the coins are still on their way
        NumberAnimation { target: cc; property: "scale"; to: 1.18; duration: 160; easing.type: Easing.OutQuad }
        NumberAnimation { target: cc; property: "scale"; to: 1; duration: 320; easing.type: Easing.OutBack }
    }
    height: Reward.size.chip; width: row.implicitWidth + 22; radius: height / 2
    color: Theme.losing ? "#4a1418" : Reward.coin.tint
    border.width: Theme.losing ? 1.5 : 0; border.color: "#ff6b6b"
    SequentialAnimation {   // a slow red pulse while they are going down
        running: Theme.losing && !Reward.calm && cc.visible; loops: Animation.Infinite
        onStopped: cc.opacity = 1
        NumberAnimation { target: cc; property: "opacity"; to: 0.55; duration: 700 }
        NumberAnimation { target: cc; property: "opacity"; to: 1; duration: 700 }
    }
    Row {
        id: row
        anchors.centerIn: parent; spacing: 7
        Coin { kind: cc.kind; size: 24; anchors.verticalCenter: parent.verticalCenter }
        Label { anchors.verticalCenter: parent.verticalCenter; text: Math.round(cc.shown); size: 16; font.weight: Font.Bold; color: Theme.losing ? "#ffb4ab" : Reward.coin.onTint }
    }
}
