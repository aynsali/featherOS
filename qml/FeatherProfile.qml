// The Feather app's first page: the profile, the season, what can be worn and the ladder of ranks.
import QtQuick
import "."

Column {
    id: pro
    spacing: 12
    readonly property var j: S.journey || ({})
    readonly property var season: j.season || ({n: 1, percent: 0, done: 0, need: 1, days_left: 0, history: [], next_level: 1, deduct: 20, bonus_over: 10, goal: {}})
    readonly property var mine: j.profile || ({card: "dawn", frame: "plain", avatar: "robin"})
    function wear(key, id) { var a = {}; a[key] = id; Theme.act("profile_save", a) }

    Row {
        width: parent.width; spacing: 12
        ProfileCard {
            width: Math.max(280, (parent.width - 12) * 0.48); height: 190
            card: pro.mine.card; avatar: pro.mine.avatar; frame: pro.mine.frame
            name: M.userName || ""; level: S.level; rank: S.rank; art: S.rank_i
            league: pro.j.league_on ? (S.league || {}).name || "" : ""
            value: (S.xp - S.xp_from) / Math.max(1, S.xp_to - S.xp_from)
            toNext: Math.max(0, S.xp_to - S.xp) + " XP to level " + (S.level + 1)
        }
        Card {
            width: parent.width - x; height: 190
            Column {
                x: 16; y: 14; width: parent.width - 32; spacing: 8
                Item {
                    width: parent.width; height: 20
                    Label { text: "Season " + pro.season.n; size: 15; font.weight: Font.DemiBold }
                    Label { anchors.right: parent.right; text: pro.season.days_left + (pro.season.days_left === 1 ? " day left" : " days left"); size: 12; color: pro.season.warn ? Theme.streak : Theme.text2 }
                }
                Label { text: pro.season.percent + "% of the goal"; size: 22; font.weight: Font.Bold }
                SeasonBar { width: parent.width; percent: pro.season.percent; bonus: pro.season.bonus_over }
                Muted { width: parent.width; size: 12; text: pro.season.done + " of " + pro.season.need + " steps done this season." }
                Muted { width: parent.width; size: 12; wrapMode: Text.Wrap
                    text: "Next season starts at level " + pro.season.next_level + " if it ended today: your level times your goal done (counted up to 100%), less " + pro.season.deduct + "%. So even a finished goal starts a little lower." }
            }
        }
    }
    BoostLine { width: parent.width }

    Label { text: "Today"; size: 16; font.weight: Font.DemiBold }
    Row {
        width: parent.width; spacing: 12
        GoalsWidget { width: 112; height: 236 }
        Card {
            width: 150; height: 236
            Column {
                anchors.centerIn: parent; width: parent.width - 20; spacing: 10
                Repeater {
                    model: [["academic", "Academic"], ["ilm", "Ilm"], ["build", "Build"]]
                    Row {
                        spacing: 10
                        readonly property int days: ((S.by_app || {})[modelData[0]] || {}).streak || 0
                        Art { anchors.verticalCenter: parent.verticalCenter; size: 34; source: Theme.img("app", modelData[0]) }
                        Column { anchors.verticalCenter: parent.verticalCenter
                            Label { text: days + (days === 1 ? " day" : " days"); size: 14; font.weight: Font.DemiBold }
                            Muted { text: modelData[1] + " streak"; size: 10 } }
                    }
                }
            }
        }
        ComingWidget { width: parent.width - 112 - 150 - 24; height: 236; skip: "" }
    }

    Label { text: "Profile card"; size: 16; font.weight: Font.DemiBold }
    Flow {
        width: parent.width; spacing: 10
        Repeater {
            model: pro.j.cards || []
            Tap {
                width: 148; height: 90; ringRadius: 18
                Accessible.name: modelData.name + (modelData.open ? "" : ", locked")
                onClicked: if (modelData.open) pro.wear("card", modelData.id); else sh.note(modelData.how)
                Image { width: parent.width; height: 68; source: Theme.img("card", modelData.id, "16"); sourceSize: Qt.size(width, height); opacity: modelData.open ? 1 : 0.35 }
                Rectangle { visible: pro.mine.card === modelData.id; width: parent.width; height: 68; radius: 16; color: "transparent"; border.width: 3; border.color: Theme.accent }
                Gl { visible: !modelData.open; x: parent.width / 2 - 11; y: 23; size: 22; name: "lock"; color: Theme.text }
                Muted { y: 72; width: parent.width; horizontalAlignment: Text.AlignHCenter; size: 11; text: modelData.open ? modelData.name : modelData.how; elide: Text.ElideRight; maximumLineCount: 1 }
            }
        }
    }
    Label { text: "Portrait and frame"; size: 16; font.weight: Font.DemiBold }
    Repeater {
        model: [["avatar", pro.j.avatars || []], ["frame", pro.j.frames || []]]
        Flow {
            id: picks
            readonly property string key: modelData[0]
            width: pro.width; spacing: 10
            Repeater {
                model: modelData[1]
                Tap {
                    width: 72; height: 86; ringRadius: 22
                    Accessible.name: modelData.name + (modelData.open ? "" : ", locked")
                    onClicked: if (modelData.open) pro.wear(picks.key, modelData.id); else sh.note(modelData.how)
                    Rectangle { width: 72; height: 72; radius: 22; color: pro.mine[picks.key] === modelData.id ? Theme.sel : Theme.s3 }
                    Image { x: 6; y: 6; width: 60; height: 60; sourceSize: Qt.size(60, 60); opacity: modelData.open ? 1 : 0.3
                        source: Theme.img("avatar", picks.key === "avatar" ? modelData.id : pro.mine.avatar, picks.key === "frame" ? modelData.id : "plain") }
                    Gl { visible: !modelData.open; x: 26; y: 26; size: 20; name: "lock"; color: Theme.text }
                    Muted { y: 73; width: parent.width; horizontalAlignment: Text.AlignHCenter; size: 10; text: modelData.name; elide: Text.ElideRight; maximumLineCount: 1 }
                }
            }
        }
    }
    Label { text: "Ranks"; size: 16; font.weight: Font.DemiBold }
    Muted { width: parent.width; size: 12; text: "A new rank every two levels. Each one pays coins the first time you reach it." }
    Flow {
        width: parent.width; spacing: 8
        Repeater {
            model: pro.j.ladder || []
            Rectangle {
                width: 92; height: 100; radius: 18
                color: index === S.rank_i ? Theme.sel : Theme.s3
                border.width: index === S.rank_i ? 2 : 0; border.color: Theme.accent
                readonly property bool reached: index <= S.rank_i
                Image { anchors.horizontalCenter: parent.horizontalCenter; y: 6; width: 52; height: 52; sourceSize: Qt.size(52, 52); source: Theme.img("rankmedal", "" + index); opacity: parent.reached ? 1 : 0.28 }
                Label { y: 60; width: parent.width - 8; x: 4; horizontalAlignment: Text.AlignHCenter; size: 10; font.weight: Font.DemiBold; text: modelData.name; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight; color: parent.reached ? Theme.text : Theme.text3 }
                Muted { y: 85; width: parent.width; horizontalAlignment: Text.AlignHCenter; size: 9; text: "Level " + modelData.level }
            }
        }
    }
    Label { visible: (pro.season.history || []).length > 0; text: "Past seasons"; size: 16; font.weight: Font.DemiBold }
    Repeater {
        model: pro.season.history || []
        Card {
            width: pro.width; height: 62
            Image { x: 14; anchors.verticalCenter: parent.verticalCenter; width: 40; height: 40; sourceSize: Qt.size(40, 40); source: Theme.img("rankmedal", "" + Math.floor((modelData.level - 1) / 2)) }
            Column {
                x: 66; anchors.verticalCenter: parent.verticalCenter
                Label { text: "Season " + modelData.n + " · level " + modelData.level + " · " + modelData.rank; size: 14; font.weight: Font.DemiBold }
                Muted { size: 12; text: modelData.percent + "% of the goal" + (modelData.ultimate ? " · Ultimate finish" : "") }
            }
        }
    }
}
