// The three themes for learning, games and Feather: a small picture of each. A tap changes it at once.
import QtQuick
import "."

Row {
    id: pick
    spacing: 12
    Repeater {
        model: ["ink", "teal", "graphite"]
        Tap {
            id: one
            required property string modelData
            readonly property var base: Reward.bases[modelData]
            readonly property var c: Theme.light ? base.light : base.dark
            readonly property bool on: Reward.base === modelData
            width: (pick.width - 24) / 3; height: 118; ringRadius: 16
            Accessible.name: base.name + (on ? ", chosen" : "")
            onClicked: Theme.act("play_theme", {theme: modelData})
            Rectangle {
                width: parent.width; height: 90; radius: 16; color: one.c.bg
                border.width: one.on ? 3 : 1; border.color: one.on ? Theme.accent : Theme.line2
                Rectangle {
                    x: 10; y: 10; width: parent.width - 20; height: 46; radius: 10; color: one.c.card
                    Rectangle { x: 10; y: 11; width: parent.width * 0.42; height: 6; radius: 3; color: one.c.text }
                    Rectangle { x: 10; y: 23; width: parent.width * 0.28; height: 5; radius: 2.5; color: one.c.text2 }
                    Rectangle { anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter; width: 34; height: 16; radius: 8; color: one.c.accent }
                }
                Row {   // the reward colours are the same in every theme
                    x: 12; y: 66; spacing: 7
                    Repeater {
                        model: ["coin", "streak", "xp", "done", "league"]
                        Rectangle { required property string modelData; width: 12; height: 12; radius: 6; color: Reward.of(modelData).bar }
                    }
                }
            }
            Label { y: 98; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: one.base.name; size: 12; font.weight: one.on ? Font.DemiBold : Font.Normal }
        }
    }
}
