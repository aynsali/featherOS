// Chests, raised buttons and the streak flame, shown before they go into the screens.
//   feather-shell --render-sheet design/Game.qml out.png 1500 1390 dark ink     (test mode only)
import QtQuick
import "../qml"

Rectangle {
    id: sheet
    color: Reward.surface.bg
    Component.onCompleted: { Reward.base = S.base; Reward.calm = true }
    component Head: Label { size: 20; font.weight: Font.Bold; color: Reward.surface.text }
    component Small: Label { size: 13; color: Reward.surface.text2 }
    component Panel: Rectangle { color: Reward.surface.card; radius: Reward.shape.card; border.width: 1; border.color: Reward.surface.line }

    Column {
        x: 36; y: 28; width: parent.width - 72; spacing: 16
        Label { text: "Chests, buttons and the streak flame"; size: 30; font.weight: Font.Bold; color: Reward.surface.text }
        Head { text: "Four chests. A bigger goal gives a better one. They are earned, never bought" }
        Panel {
            width: parent.width; height: 790
            Column {
                x: 20; y: 16; spacing: 4
                Row {
                    Item { width: 250; height: 24 }
                    Repeater { model: ["Waiting", "Shaking", "Opening", "Open"]; Small { required property string modelData; width: 280; horizontalAlignment: Text.AlignHCenter; text: modelData; font.weight: Font.DemiBold } }
                }
                Repeater {
                    model: [["wood", "Wooden chest", "All of today's quests"], ["silver", "Silver chest", "All of the week's quests"], ["gold", "Gold chest", "Moving up a league"], ["gem", "Gem chest", "Reaching the season's goal"]]
                    Row {
                        id: line
                        required property var modelData
                        Item { width: 250; height: 182
                            Column { anchors.verticalCenter: parent.verticalCenter; spacing: 4
                                Label { text: line.modelData[1]; size: 18; font.weight: Font.Bold; color: Reward.surface.text }
                                Small { text: line.modelData[2] } } }
                        Item { width: 280; height: 182; ChestArt { anchors.centerIn: parent; width: 176; tier: line.modelData[0] } }
                        Item { width: 280; height: 182; ChestArt { anchors.centerIn: parent; width: 176; tier: line.modelData[0]; tilt: -7 } }
                        Item { width: 280; height: 182; ChestArt { anchors.centerIn: parent; width: 176; tier: line.modelData[0]; lift: 0.76 } }
                        Item { width: 280; height: 182
                            Image { anchors.centerIn: parent; anchors.verticalCenterOffset: -8; width: 208; height: 208; sourceSize: Qt.size(208, 208); opacity: 0.55; source: Theme.img("rays", line.modelData[0] === "gem" ? "ff9be0" : "ffd257") }
                            ChestArt { anchors.centerIn: parent; width: 176; tier: line.modelData[0]; lift: 1 } }
                    }
                }
            }
        }
        Head { text: "Raised buttons, in learning apps and Feather. Settings and Files keep the flat ones" }
        Panel {
            width: parent.width; height: 116
            Row {
                anchors.centerIn: parent; spacing: 34
                Repeater {
                    model: [["Done", "done", "Done", "check", false, false], ["Pressed", "done", "Done", "check", true, false], ["Finished", "done", "Done", "", false, true],
                            ["Claim", "coin", "Claim", "coin", false, false], ["Start", "xp", "Start", "play", false, false], ["Continue", "xp", "Continue", "forward", false, false]]
                    Column {
                        required property var modelData
                        spacing: 8
                        GameButton { meaning: parent.modelData[1]; label: parent.modelData[2]; icon: parent.modelData[3]; held: parent.modelData[4]; done: parent.modelData[5]; width: 170 }
                        Small { anchors.horizontalCenter: parent.horizontalCenter; text: parent.modelData[0]; size: 11 }
                    }
                }
            }
        }
        Head { text: "Streak flame" }
        Panel {
            width: parent.width; height: 186
            Row {
                anchors.centerIn: parent; spacing: 100
                Repeater {
                    model: [[0, "Before today's first lesson", "Waiting"], [3, "From the first day", "3 days"], [12, "From 7 days", "12 days"], [45, "From 30 days", "45 days"], [120, "From 100 days", "120 days"]]
                    Column {
                        required property var modelData
                        spacing: 6
                        StreakFlame { anchors.horizontalCenter: parent.horizontalCenter; days: parent.modelData[0] }
                        Label { anchors.horizontalCenter: parent.horizontalCenter; text: parent.modelData[2]; size: 17; font.weight: Font.Bold; color: parent.modelData[0] ? Reward.streak.bar : Reward.surface.text2 }
                        Small { anchors.horizontalCenter: parent.horizontalCenter; text: parent.modelData[1]; size: 11 }
                    }
                }
            }
        }
    }
}
