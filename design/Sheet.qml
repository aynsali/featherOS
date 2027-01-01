// The reference sheet: colours, materials, components and rules, drawn from the real tokens and parts.
//   feather-shell --render-sheet design/Sheet.qml out.png 1500 1900 dark ink     (test mode only)
import QtQuick
import "../qml"

Rectangle {
    id: sheet
    color: Reward.surface.bg
    Component.onCompleted: { Reward.base = S.base; Reward.calm = true }

    component Head: Label { size: 20; font.weight: Font.Bold; color: Reward.surface.text }
    component Small: Label { size: 12; color: Reward.surface.text2 }
    component Panel: Rectangle { color: Reward.surface.card; radius: Reward.shape.card; border.width: 1; border.color: Reward.surface.line }

    Column {
        x: 36; y: 30; width: parent.width - 72; spacing: 18
        Item {
            width: parent.width; height: 44
            Label { text: "Feather gamification design system"; size: 30; font.weight: Font.Bold; color: Reward.surface.text }
            Small { anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; text: (Reward.light ? "Light" : "Dark") + " · source: design/tokens.json" }
        }

        Head { text: "Reward colours. Each keeps one meaning on every wallpaper" }
        Grid {
            columns: 5; spacing: 14
            Repeater {
                model: Reward.meanings
                Panel {
                    readonly property var c: Reward.of(modelData)
                    width: (sheet.width - 72 - 56) / 5; height: 150
                    Rectangle { x: 14; y: 14; width: 40; height: 40; radius: 14; color: parent.c.fill; Gl { anchors.centerIn: parent; size: 22; name: parent.parent.c.icon; color: parent.parent.c.onFill } }
                    Label { x: 64; y: 13; text: modelData === "xp" ? "XP" : modelData.charAt(0).toUpperCase() + modelData.slice(1); size: 15; font.weight: Font.Bold; color: Reward.surface.text }
                    Small { x: 64; y: 34; width: parent.width - 74; text: parent.c.says; size: 10; elide: Text.ElideRight; wrapMode: Text.NoWrap }
                    Rectangle { x: 14; y: 64; width: (parent.width - 36) / 2; height: 34; radius: 17; color: parent.c.fill; border.width: 2; border.color: parent.c.line
                        Label { anchors.centerIn: parent; text: "Button"; size: 12; font.weight: Font.Bold; color: parent.parent.c.onFill } }
                    Rectangle { x: parent.width / 2 + 4; y: 64; width: (parent.width - 36) / 2; height: 34; radius: 12; color: parent.c.tint
                        Label { anchors.centerIn: parent; text: "Tinted card"; size: 11; font.weight: Font.DemiBold; color: parent.parent.c.onTint } }
                    RewardBar { x: 14; y: 110; width: parent.width - 28; meaning: modelData; value: 0.64 }
                    Small { x: 14; y: 126; text: parent.c.fill + "  on  " + parent.c.tint; size: 9 }
                }
            }
        }

        Head { text: "Badge materials. Each one has its own shape and gains ornament as it rises" }
        Panel {
            width: parent.width; height: 250
            Row {
                anchors.horizontalCenter: parent.horizontalCenter; y: 14; spacing: 24
                Repeater {
                    model: ["bronze", "silver", "gold", "sapphire", "emerald", "diamond", "ultimate"]
                    Column {
                        width: 170; spacing: 6
                        BadgeFrame { anchors.horizontalCenter: parent.horizontalCenter; material: modelData; size: 128; steps: 3 }
                        Label { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.charAt(0).toUpperCase() + modelData.slice(1); size: 13; font.weight: Font.Bold; color: Reward.surface.text }
                        Small { anchors.horizontalCenter: parent.horizontalCenter; text: Reward.material[modelData].says; size: 10 }
                        Row {
                            anchors.horizontalCenter: parent.horizontalCenter; spacing: 10
                            BadgeFrame { material: modelData; size: 32; anchors.verticalCenter: parent.verticalCenter }
                            BadgeFrame { material: modelData; size: 22; anchors.verticalCenter: parent.verticalCenter }
                            BadgeFrame { material: modelData; size: 32; locked: true; anchors.verticalCenter: parent.verticalCenter }
                        }
                    }
                }
            }
        }

        Head { text: "Components" }
        Row {
            spacing: 14
            Panel {
                width: 330; height: 356
                Column {
                    x: 18; y: 16; spacing: 16
                    Small { text: "Reward button: waiting, square, empty" }
                    RewardButton { count: 5 }
                    Row { spacing: 16
                        RewardButton { stacked: true; label: "Claim"; width: 86; height: 82 }
                        RewardButton { waiting: false }
                    }
                    Small { text: "Coin counters" }
                    Row { spacing: 8; CoinCounter { kind: "g"; value: 14 } CoinCounter { kind: "s"; value: 23 } CoinCounter { kind: "b"; value: 37 } }
                }
            }
            Panel {
                width: 340; height: 356
                Grid {
                    x: 14; y: 14; columns: 2; spacing: 12
                    StatTile { width: 150; meaning: "xp"; value: "970"; label: "XP today"; part: 0.7 }
                    StatTile { width: 150; meaning: "streak"; value: "12"; label: "days in a row"; part: 1 }
                    StatTile { width: 150; meaning: "league"; value: "3rd"; label: "Magpie league"; part: 0.4 }
                    StatTile { width: 150; meaning: "season"; value: "64%"; label: "Season 2"; part: 0.64 }
                }
                Row {
                    x: 20; y: 276; spacing: 22
                    Repeater {
                        model: ["xp", "done", "quest", "boost", "token"]
                        Ring { width: 40; height: 40; radius_: 16; thick: Reward.progress.ringSmall; glide: false; colour: Reward.of(modelData).bar; value: 0.7 }
                    }
                }
            }
            Panel {
                width: 380; height: 356
                Column {
                    x: 14; y: 14; width: parent.width - 28; spacing: 10
                    RewardQuestRow { width: parent.width; title: "Get 20 answers right"; have: 12; need: 20; reward: "+10 XP" }
                    RewardQuestRow { width: parent.width; title: "One English lesson"; have: 1; need: 1; reward: "+5 XP" }
                    Row {
                        spacing: 12
                        TokenCard { width: 170; minutes: 15; kind: "screen"; note: "Use by 20 January" }
                        TokenCard { width: 170; minutes: 30; kind: "game"; note: "A gift" }
                    }
                }
            }
            RewardCelebration { width: 320; height: 356; material: "gold"; title: "New rank: Breeze Rider"; line: "Level 17"; coins: 3 }
        }

        Head { text: "Rules" }
        Panel {
            width: parent.width; height: 176
            Row {
                x: 18; y: 14; spacing: 40
                Label {
                    width: 620; wrapMode: Text.Wrap; size: 13; lineHeight: 1.35; color: Reward.surface.text
                    text: "• Colour means game. Game colours appear only in the learning apps, Feather, games and puzzles and their home widgets.\n• Settings, Files and the rest of the system keep the wallpaper's colours.\n• One strong colour leads a view, a second may support it. Everything else is surface and text.\n• Gold is only for coins, chests and rewards, so it stays special.\n• Colour never says a state alone: a word, a tick or a shape says it too."
                }
                Label {
                    width: 620; wrapMode: Text.Wrap; size: 13; lineHeight: 1.35; color: Reward.surface.text
                    text: "• Shapes: chip 14, row 18, card 26, hero 32, buttons are pills.\n• Numbers: 40 and 26, bold. Titles 17, words 14, labels 12.\n• Motion: press 90 ms, bar fill 500 ms, earn 420 ms, celebrate 1.2 s.\n• Calm motion (also for slow laptops): no glow or sweep, bars set at once, short fades.\n• Every colour pair is checked for contrast on all five wallpapers before the files are written."
                }
            }
        }
    }
}
