// Rewards: quests by day, week and month, the parent's goals, the weekly rank and streak calendar,
// badges with levels, and the shop. Nothing is random and nothing is taken away.
import QtQuick
import QtQuick.Layouts
import "."

Item {
    id: rewards
    property string tab: "quests"
    property string cat: "Feathers"
    function have(c) { return Object.keys(c).every(function (k) { return S.wallet[k] >= c[k] }) }
    readonly property var board: S.board || ({daily: {quests: [], ends: ""}, weekly: {quests: [], ends: ""}, monthly: {quests: [], ends: ""}})
    readonly property var month: S.month || ({name: "", points: 0, goal: 40, got: false, medals: []})
    readonly property var rank: S.league || ({name: "Wren", next: "Finch", tier: 0, xp: 0, target: 120, last: null})
    readonly property var byApp: S.by_app || ({})
    readonly property var goals: S.goals || []
    readonly property var appOrder: ["academic", "ilm", "build", "english", "arabic", "typing"].filter(function (a) { return !!rewards.byApp[a] })
    readonly property var appTint: ({academic: "#5b8def", ilm: "#2fa98c", build: "#9a78e8", english: "#d94f70", arabic: "#1f8f6b", typing: "#4a63c8"})

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        // ---------- level, streak, coins ----------
        Card {
            Layout.fillWidth: true
            implicitHeight: 92
            Emblem { x: 16; anchors.verticalCenter: parent.verticalCenter; size: 62 }
            Column {
                x: 92; anchors.verticalCenter: parent.verticalCenter
                width: Math.max(160, stats.x - x - 20)
                spacing: 6
                Label { text: "Level " + S.level + ", " + S.rank; size: 20; font.weight: Font.DemiBold }
                Bar { width: parent.width; implicitHeight: 10; radius: 5; value: (S.xp - S.xp_from) / Math.max(1, S.xp_to - S.xp_from) }
                Muted { text: Math.max(0, S.xp_to - S.xp) + " XP to the next level"; size: 12 }
            }
            Row {
                id: stats
                anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
                spacing: 18
                Column {
                    anchors.verticalCenter: parent.verticalCenter
                    Label { anchors.horizontalCenter: parent.horizontalCenter; text: S.streak; size: 24; font.weight: Font.Bold; color: Theme.streak }
                    Muted { text: "day streak"; size: 12; wrapMode: Text.NoWrap }
                }
                Repeater {
                    model: ["g", "s", "b"]
                    Column {
                        anchors.verticalCenter: parent.verticalCenter
                        Coin { anchors.horizontalCenter: parent.horizontalCenter; kind: modelData; size: 28 }
                        Label { anchors.horizontalCenter: parent.horizontalCenter; text: S.wallet[modelData]; size: 14; font.weight: Font.Bold }
                    }
                }
                Cta {
                    id: claim
                    anchors.verticalCenter: parent.verticalCenter
                    visible: S.ready.length > 0
                    label: "Open chest (" + S.ready.length + ")"; icon: "gift"
                    onClicked: Theme.claim()
                    SequentialAnimation on anchors.verticalCenterOffset {
                        running: claim.visible && rewards.visible; loops: 3
                        NumberAnimation { to: -6; duration: 130; easing.type: Easing.OutQuad }
                        NumberAnimation { to: 0; duration: 130; easing.type: Easing.InQuad }
                        PauseAnimation { duration: 700 }
                    }
                }
            }
        }
        Tabs {
            Layout.alignment: Qt.AlignHCenter
            list: [["quests", "Quests"], ["goals", "Goals"], ["rank", "Rank and streaks"], ["badges", "Badges"], ["shop", "Shop"]]
            current: rewards.tab
            onPicked: function (k) { rewards.tab = k }
        }
        Scroll {
            id: page
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            // ---------- quests ----------
            Row {
                visible: rewards.tab === "quests"
                width: parent.width
                spacing: 12
                Column {
                    id: lists
                    width: parent.width - (apps.visible ? apps.width + 12 : 0)
                    spacing: 10
                    Rectangle {
                        width: parent.width; height: 86; radius: 20; color: "#6d4fd6"
                        Column {
                            x: 18; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 36; spacing: 7
                            Label { text: rewards.month.name + " medal"; size: 19; font.weight: Font.DemiBold; color: "#ffffff" }
                            Bar { width: parent.width; implicitHeight: 12; radius: 6; fill: "#ffd166"; color: "#4f37a8"; value: rewards.month.points / Math.max(1, rewards.month.goal) }
                            Label { size: 12; color: "#e9e1ff"; text: rewards.month.got ? "Earned. It stays on your shelf." : rewards.month.points + " of " + rewards.month.goal + " points. A daily quest gives 1, a weekly quest 4." }
                        }
                    }
                    Repeater {
                        model: [["daily", "Today"], ["weekly", "This week"], ["monthly", "This month"]]
                        Column {
                            width: lists.width
                            spacing: 8
                            readonly property var part: rewards.board[modelData[0]]
                            Row {
                                spacing: 10
                                Label { text: modelData[1]; size: 16; font.weight: Font.DemiBold }
                                Muted { text: parent.parent.part.ends; size: 12; wrapMode: Text.NoWrap; anchors.verticalCenter: parent.verticalCenter }
                            }
                            Repeater { model: parent.part.quests; QuestRow { width: lists.width; quest: modelData } }
                        }
                    }
                    Muted { visible: (S.quests || []).length > 0; width: parent.width; text: "Chores from your parent are under Today on the home screen."; size: 12 }
                }
                Card {
                    id: apps
                    visible: page.width > 640
                    width: 250
                    height: appList.height + 28
                    Column {
                        id: appList
                        x: 14; y: 14; width: parent.width - 28; spacing: 11
                        Label { text: "This week"; font.weight: Font.DemiBold }
                        Repeater {
                            model: rewards.appOrder
                            Column {
                                width: appList.width
                                spacing: 4
                                readonly property var row: rewards.byApp[modelData]
                                Item {
                                    width: parent.width; height: 18
                                    Label { text: (Theme.apps[modelData] || [modelData])[0]; size: 13; font.weight: Font.Medium }
                                    Label { anchors.right: parent.right; text: parent.parent.row.streak + (parent.parent.row.streak === 1 ? " day" : " days"); size: 12; color: parent.parent.row.streak ? Theme.streak : Theme.text3 }
                                }
                                Bar { width: parent.width; fill: rewards.appTint[modelData] || Theme.accent; value: row.into / Math.max(1, row.need) }
                                Muted { text: "Level " + row.level + " · " + row.week_xp + " XP this week"; size: 11 }
                            }
                        }
                    }
                }
            }

            // ---------- goals from the parent ----------
            Muted { visible: rewards.tab === "goals" && rewards.goals.length === 0; width: parent.width; text: "No goals yet. When your parent sets one, it shows here with its reward and its last day." }
            Repeater {
                model: rewards.tab === "goals" ? rewards.goals : []
                Card {
                    width: parent.width
                    height: goal.height + 30
                    opacity: modelData.status === "ended" ? 0.55 : 1
                    Column {
                        id: goal
                        x: 18; y: 15; width: parent.width - 36; spacing: 7
                        Item {
                            width: parent.width; height: 22
                            Label { text: modelData.title; size: 17; font.weight: Font.DemiBold; width: parent.width - when.width - 10; elide: Text.ElideRight }
                            Label { id: when; anchors.right: parent.right; size: 13; color: modelData.status === "done" ? Theme.accent : Theme.text2
                                text: modelData.status === "done" ? "Reached" : modelData.status === "ended" ? "Ended" : modelData.days_left === 0 ? "Last day today" : modelData.days_left + (modelData.days_left === 1 ? " day left" : " days left") }
                        }
                        Muted { width: parent.width; text: modelData.what + " · Reward: " + modelData.reward }
                        Bar { width: parent.width; implicitHeight: 10; radius: 5; value: modelData.have / Math.max(1, modelData.need) }
                        Muted { size: 12; text: (modelData.counts_lessons ? modelData.have + " of " + modelData.need + " lessons" : modelData.have + "% of " + modelData.need + "%")
                                + (modelData.blocked ? " · Part of it is locked. Ask your parent to unlock it." : modelData.owed ? " · Your parent will give you this one." : "") }
                    }
                }
            }

            // ---------- rank and streaks ----------
            Row {
                visible: rewards.tab === "rank"
                width: parent.width
                spacing: 12
                Card {
                    width: (parent.width - 12) / 2
                    height: 270
                    Column {
                        x: 18; y: 16; width: parent.width - 36; spacing: 10
                        Label { text: "Your rank"; font.weight: Font.DemiBold }
                        Emblem { anchors.horizontalCenter: parent.horizontalCenter; size: 76; skin: ["emerald", "sapphire", "rose", "gold", "obsidian"][rewards.rank.tier % 5] }
                        Label { anchors.horizontalCenter: parent.horizontalCenter; text: rewards.rank.name; size: 26; font.weight: Font.Bold }
                        Bar { width: parent.width; implicitHeight: 12; radius: 6; value: rewards.rank.xp / Math.max(1, rewards.rank.target) }
                        Muted { width: parent.width; horizontalAlignment: Text.AlignHCenter
                            text: rewards.rank.xp >= rewards.rank.target ? "You will move up to " + rewards.rank.next + " on Monday." : rewards.rank.xp + " of " + rewards.rank.target + " XP this week to reach " + rewards.rank.next + ". You only race your own past weeks." }
                    }
                }
                Card {
                    width: (parent.width - 12) / 2
                    height: 270
                    Column {
                        x: 18; y: 16; width: parent.width - 36; spacing: 8
                        Label { text: "Last five weeks"; font.weight: Font.DemiBold }
                        Grid {
                            id: cal
                            columns: 7; spacing: 5
                            readonly property real cell: Math.floor((parent.width - 30) / 7)
                            Repeater { model: ["M", "T", "W", "T", "F", "S", "S"]; Label { width: cal.cell; horizontalAlignment: Text.AlignHCenter; text: modelData; size: 11; color: Theme.text3 } }
                            Repeater {
                                model: rewards.tab === "rank" ? S.calendar || [] : []
                                Rectangle {
                                    width: cal.cell; height: 26; radius: 9
                                    color: modelData.apps === 0 ? Theme.s2 : Qt.rgba(1.0, 0.66, 0.2, Math.min(1, 0.4 + modelData.apps * 0.2))
                                    opacity: modelData.ahead ? 0.3 : 1
                                    border.width: modelData.today ? 2 : 0; border.color: Theme.text
                                    Label { anchors.centerIn: parent; text: modelData.d; size: 11; color: modelData.apps ? "#3a2200" : Theme.text2 }
                                }
                            }
                        }
                        Muted { width: parent.width; size: 12; text: "Streak freezes: " + (S.freezes || 0) + " of 2. One covers a missed day. A full week earns one." }
                    }
                }
            }

            // ---------- badges ----------
            Flow {
                visible: rewards.tab === "badges"
                width: parent.width
                spacing: 10
                Repeater {
                    model: rewards.tab === "badges" ? S.trophies || [] : []
                    Card {
                        width: Math.floor((page.width - 34) / Math.max(1, Math.floor(page.width / 250)))
                        height: 84
                        Rectangle {
                            x: 12; anchors.verticalCenter: parent.verticalCenter; width: 52; height: 52; radius: 26
                            color: modelData.level ? (rewards.appTint[modelData.app] || "#c98a1b") : Theme.s2
                            Label { anchors.centerIn: parent; text: modelData.level; size: 20; font.weight: Font.Bold; color: modelData.level ? "#ffffff" : Theme.text3 }
                        }
                        Column {
                            x: 74; anchors.verticalCenter: parent.verticalCenter; width: parent.width - x - 14; spacing: 5
                            Label { width: parent.width; text: modelData.title; font.weight: Font.DemiBold; elide: Text.ElideRight }
                            Bar { width: parent.width; value: (modelData.value - modelData.from) / Math.max(1, modelData.next - modelData.from) }
                            Muted { size: 11; text: modelData.value + " of " + modelData.next + " " + modelData.unit }
                        }
                    }
                }
            }
            Label { visible: rewards.tab === "badges" && rewards.month.medals.length > 0; text: "Month medals: " + rewards.month.medals.join(", "); size: 14 }
            Label { visible: rewards.tab === "badges"; text: "Medals"; size: 16; font.weight: Font.DemiBold }
            Flow {
                visible: rewards.tab === "badges"
                width: parent.width
                spacing: 12
                Repeater {
                    model: rewards.tab === "badges" ? S.badges : []
                    Column {
                        width: 112
                        opacity: modelData.got ? 1 : 0.25
                        spacing: 4
                        Art { anchors.horizontalCenter: parent.horizontalCenter; size: 100; source: Theme.img("medal", modelData.medal, modelData.title) + (modelData.got ? "" : "/grey") }
                        Muted { width: parent.width; horizontalAlignment: Text.AlignHCenter; text: modelData.how; size: 11 }
                    }
                }
            }

            // ---------- the Fun Market ----------
            RowLayout {
                visible: rewards.tab === "shop"
                width: parent.width
                spacing: 10
                Repeater {
                    model: ["g", "s", "b"]
                    Row {
                        spacing: 8
                        Coin { kind: modelData; size: 36 }
                        Label { anchors.verticalCenter: parent.verticalCenter; text: S.wallet[modelData]; size: 22; font.weight: Font.Bold }
                    }
                }
                Item { Layout.fillWidth: true }
                Cta { small: true; ghost: true; label: "10 bronze to 1 silver"; enabled: S.wallet.b >= 10; onClicked: Theme.act("exchange", {coin: "b"}) }
                Cta { small: true; ghost: true; label: "10 silver to 1 gold"; enabled: S.wallet.s >= 10; onClicked: Theme.act("exchange", {coin: "s"}) }
                Cta { small: true; ghost: true; label: "1 gold to 10 silver"; enabled: S.wallet.g >= 1; onClicked: Theme.act("exchange", {coin: "g"}) }
            }
            Tabs {
                visible: rewards.tab === "shop"
                anchors.horizontalCenter: parent.horizontalCenter
                list: [["Feathers", "Feathers"], ["Themes", "Themes"], ["Boosts", "Boosts"], ["Family", "Family"]]
                current: rewards.cat
                onPicked: function (k) { rewards.cat = k }
            }
            Posters {
                id: shelf
                visible: rewards.tab === "shop"
                Repeater {
                    model: rewards.tab === "shop" ? S.items.filter(function (i) { return i.cat === rewards.cat }) : []
                    Poster {
                        readonly property var it: modelData
                        readonly property bool own: (it.kind === "skin" || it.kind === "theme") && !!S.owned[it.id]
                        readonly property bool inUse: own && (S.skin === it.skin || S.accent === it.accent)
                        readonly property bool waiting: S.requests.some(function (q) { return q.item === it.id && q.status === "waiting" })
                        readonly property var boss: it.need ? S.arena.bosses.filter(function (b) { return b.id === it.need })[0] : null
                        readonly property bool gated: !!boss && !boss.beaten
                        readonly property bool locked: S.level < it.lv || gated
                        width: shelf.cell
                        title: it.title
                        sub: it.sub
                        cost: own ? null : it.cost
                        plain: own ? "Yours" : ""
                        action: own ? (inUse ? "Take off" : "Use") : waiting ? "Waiting for parent" : gated ? "Beat " + boss.title : locked ? "Level " + it.lv : rewards.have(it.cost) ? "Buy" : "Not enough coins"
                        able: own || !(waiting || locked || !rewards.have(it.cost))
                        onPressed: Theme.act("buy", {item: it.id})
                        Emblem { visible: !!it.skin; anchors.centerIn: parent; size: 66; skin: it.skin || "gold" }
                        Rectangle { visible: !!it.accent; anchors.centerIn: parent; width: 54; height: 54; radius: 27; color: it.accent ? Theme.accents[it.accent][0] : "transparent" }
                        Gl { visible: !it.skin && !it.accent; anchors.centerIn: parent; size: 46; name: ({shield: "shield", time: "clock", clock: "clock", heart: "heart", game: "play"})[it.kind] || "gift" }
                    }
                }
            }

        }
    }

    Enter { id: turn; item: page; rise: 12; from: 1; time: 250 }
    onTabChanged: turn.go()
}
