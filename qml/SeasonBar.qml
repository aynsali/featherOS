// How far the season goal is, with the mark for reaching it and the further mark for an ultimate finish.
import QtQuick
import "."

Item {
    id: bar
    property int percent: 0
    property int bonus: 10
    property color track: Theme.line2
    readonly property real span: Math.max(100 + bonus, Math.min(150, percent))
    implicitHeight: 26
    Rectangle {
        y: 8; width: parent.width; height: 10; radius: 5; color: bar.track
        Rectangle {
            width: parent.width * Math.min(1, bar.percent / bar.span); height: 10; radius: 5
            visible: width > 0
            color: bar.percent >= 100 ? Reward.coin.bar : Theme.accent
        }
    }
    Repeater {
        model: [[100, "flag"], [100 + bar.bonus, "sparkle-fill"]]
        Rectangle {
            x: Math.min(bar.width - width, bar.width * modelData[0] / bar.span - width / 2); y: 2
            width: 22; height: 22; radius: 11
            color: bar.percent >= modelData[0] ? Reward.coin.fill : Theme.s3
            border.width: 1; border.color: bar.percent >= modelData[0] ? Reward.coin.line : Theme.line2
            Gl { anchors.centerIn: parent; size: 12; name: modelData[1]; color: bar.percent >= modelData[0] ? Reward.coin.onFill : Theme.text2 }
        }
    }
}
