// Three choices for the surfaces of learning and games, each with the same Academic page and Feather profile.
//   feather-shell --render-sheet design/Bases.qml out.png 1500 1180 dark ink     (test mode only)
import QtQuick
import "../qml"

Rectangle {
    id: sheet
    color: Reward.light ? "#c9ced8" : "#05070a"
    Component.onCompleted: Reward.calm = true

    Label { x: 30; y: 22; text: "Surfaces for learning and games: pick one (" + (Reward.light ? "light" : "dark") + ")"; size: 26; font.weight: Font.Bold; color: Reward.light ? "#141e2b" : "#eef3f9" }

    Row {
        x: 30; y: 74; spacing: 24
        Repeater {
            model: [["ink", "A · Deep ink (I recommend this)"], ["teal", "B · Blue-green"], ["graphite", "C · Graphite"]]
            Column {
                id: col
                width: (sheet.width - 60 - 48) / 3; spacing: 14
                readonly property var f: Reward.light ? Reward.bases[modelData[0]].light : Reward.bases[modelData[0]].dark
                Label { text: modelData[1]; size: 17; font.weight: Font.Bold; color: Reward.light ? "#141e2b" : "#eef3f9" }

                // ---------- an Academic page ----------
                Rectangle {
                    width: parent.width; height: 500; radius: 24; color: col.f.bg; border.width: 1; border.color: col.f.line
                    Label { x: 20; y: 16; text: "Academic"; size: 13; color: col.f.text2 }
                    Label { x: 20; y: 34; text: "Physics"; size: 26; font.weight: Font.Bold; color: col.f.text }
                    RewardBar { x: 20; y: 78; width: parent.width - 40; meaning: "done"; value: 0.38; track: col.f.raised }
                    Label { x: 20; y: 94; text: "5 of 13 chapters done"; size: 12; color: col.f.text2 }
                    Rectangle {
                        x: 16; y: 120; width: parent.width - 32; height: 92; radius: 22; color: col.f.card; border.width: 1; border.color: col.f.line
                        Label { x: 16; y: 14; text: "Continue"; size: 11; color: col.f.text2 }
                        Label { x: 16; y: 32; width: parent.width - 140; text: "Motion"; size: 18; font.weight: Font.Bold; color: col.f.text }
                        Label { x: 16; y: 60; text: "গতি"; size: 14; color: col.f.text2 }
                        Rectangle { anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; width: 96; height: 40; radius: 20; color: Reward.xp.fill
                            Label { anchors.centerIn: parent; text: "Start"; size: 14; font.weight: Font.Bold; color: Reward.xp.onFill } }
                    }
                    Column {
                        x: 16; y: 224; width: parent.width - 32; spacing: 10
                        Repeater {
                            model: [["Physical quantities", "ভৌত রাশি এবং পরিমাপ", "Gold", "coin"], ["Motion", "গতি", "2 of 4", "xp"], ["Force", "বল", "Not started", ""], ["Work, power and energy", "কাজ, ক্ষমতা ও শক্তি", "Locked", ""]]
                            Rectangle {
                                width: parent.width; height: 58; radius: 18; color: col.f.card
                                Rectangle {
                                    x: 10; anchors.verticalCenter: parent.verticalCenter; width: 38; height: 38; radius: 14
                                    color: modelData[3] ? Reward.of(modelData[3]).fill : col.f.raised
                                    Gl { anchors.centerIn: parent; size: 18; name: modelData[2] === "Locked" ? "lock" : modelData[3] === "coin" ? "check" : "book"; color: modelData[3] ? Reward.of(modelData[3]).onFill : col.f.text2 }
                                }
                                Label { x: 60; y: 10; width: parent.width - 160; text: modelData[0]; size: 14; font.weight: Font.DemiBold; color: col.f.text; elide: Text.ElideRight; wrapMode: Text.NoWrap }
                                Label { x: 60; y: 32; width: parent.width - 160; text: modelData[1]; size: 12; color: col.f.text2; elide: Text.ElideRight; wrapMode: Text.NoWrap }
                                Label { anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter; text: modelData[2]; size: 12; font.weight: Font.Bold; color: modelData[3] ? Reward.of(modelData[3]).bar : col.f.text2 }
                            }
                        }
                    }
                }

                // ---------- the Feather profile ----------
                Rectangle {
                    width: parent.width; height: 500; radius: 24; color: col.f.bg; border.width: 1; border.color: col.f.line
                    Rectangle {
                        x: 16; y: 16; width: parent.width - 32; height: 128; radius: 22; color: col.f.card; border.width: 1; border.color: col.f.line
                        BadgeFrame { x: 14; anchors.verticalCenter: parent.verticalCenter; material: "gold"; size: 96; steps: 3 }
                        Label { x: 124; y: 22; text: "Kid"; size: 22; font.weight: Font.Bold; color: col.f.text }
                        Label { x: 124; y: 54; text: "Level 17 · Breeze Rider"; size: 14; color: col.f.text }
                        RewardBar { x: 124; y: 82; width: parent.width - 144; meaning: "xp"; value: 0.45; track: col.f.raised }
                        Label { x: 124; y: 98; text: "320 XP to level 18"; size: 11; color: col.f.text2 }
                    }
                    Row {
                        x: 16; y: 156; spacing: 10
                        readonly property real cell: (col.width - 52) / 3
                        StatTile { width: parent.cell; height: 104; meaning: "streak"; value: "12"; label: "day streak" }
                        StatTile { width: parent.cell; height: 104; meaning: "league"; value: "3rd"; label: "in Magpie" }
                        StatTile { width: parent.cell; height: 104; meaning: "season"; value: "64%"; label: "Season 2" }
                    }
                    Column {
                        x: 16; y: 272; width: parent.width - 32; spacing: 10
                        RewardQuestRow { width: parent.width; title: "Get 20 answers right"; have: 12; need: 20; reward: "+10 XP" }
                        RewardQuestRow { width: parent.width; title: "One English lesson"; have: 1; need: 1; reward: "+5 XP" }
                    }
                    Row {
                        x: 16; y: 426; spacing: 8
                        RewardButton { count: 5; height: 52 }
                        CoinCounter { kind: "g"; value: 14; anchors.verticalCenter: parent.verticalCenter }
                        CoinCounter { kind: "s"; value: 23; anchors.verticalCenter: parent.verticalCenter }
                    }
                }
            }
        }
    }
}
