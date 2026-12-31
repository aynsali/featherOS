import QtQuick
import QtQuick.Layouts
import "."

Item {
    id: rewards
    property string tab: "journey"
    property string cat: "Feathers"
    function have(c) { return Object.keys(c).every(function (k) { return S.wallet[k] >= c[k] }) }

    ColumnLayout {
        anchors.fill: parent
        spacing: 14
        RowLayout {
            Label { Layout.fillWidth: true; text: "Rewards"; size: 22; tight: -0.025; font.weight: Font.DemiBold }
            Muted { text: "Coins come from learning, never real money"; wrapMode: Text.NoWrap; size: 13 }
        }
        Tabs { Layout.alignment: Qt.AlignHCenter; list: [["journey", "Journey"], ["market", "Fun Market"], ["medals", "Medals"]]; current: rewards.tab; onPicked: function (k) { rewards.tab = k } }
        Scroll {
            id: page
            Layout.fillWidth: true
            Layout.fillHeight: true

            // ---------- journey ----------
            Card {
                visible: rewards.tab === "journey"
                width: parent.width
                height: 108
                Emblem { x: 18; anchors.verticalCenter: parent.verticalCenter; size: 72 }
                Column {
                    x: 102
                    width: parent.width - x - 20 - (claim.visible ? claim.width + 12 : 0)
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 6
                    Label { text: "Level " + S.level + ", " + S.rank; size: 22; tight: -0.025; font.weight: Font.DemiBold }
                    Muted { width: parent.width; text: S.xp + " XP, " + Math.max(0, S.xp_to - S.xp) + " more for the next level" }
                    Bar { width: parent.width; value: (S.xp - S.xp_from) / Math.max(1, S.xp_to - S.xp_from) }
                }
                Cta { id: claim; visible: S.ready.length > 0; label: "Claim coins"; anchors.right: parent.right; anchors.rightMargin: 20; anchors.verticalCenter: parent.verticalCenter; onClicked: Theme.claim() }
            }
            Repeater {
                model: rewards.tab === "journey" ? S.ready.slice(0, 6) : []
                RowLayout {
                    width: parent.width
                    Label { Layout.fillWidth: true; text: modelData.why; elide: Text.ElideRight }
                    Price { cost: modelData.c }
                }
            }
            Grid {
                visible: rewards.tab === "journey"
                width: parent.width
                columns: 5
                spacing: 8
                Repeater {
                    model: ["Spark", "Scout", "Explorer", "Maker", "Builder", "Scholar", "Artisan", "Sage", "Master", "Legend"]
                    Rectangle {
                        width: (parent.width - 32) / 5
                        height: 96
                        radius: 18
                        color: Theme.s1
                        opacity: index <= S.rank_i ? 1 : 0.45
                        border.width: index === S.rank_i ? 2 : 0
                        border.color: Theme.accent
                        Column {
                            anchors.centerIn: parent
                            Emblem { anchors.horizontalCenter: parent.horizontalCenter; size: 34; skin: ["emerald", "sapphire", "emerald", "sapphire", "rose", "rose", "emerald", "obsidian", "gold", "gold"][index] }
                            Label { anchors.horizontalCenter: parent.horizontalCenter; text: modelData; size: 12; font.weight: Font.Bold }
                            Label { anchors.horizontalCenter: parent.horizontalCenter; text: (index * 5 + 1) + " to " + (index * 5 + 5); size: 12 }
                        }
                    }
                }
            }

            // ---------- the Fun Market ----------
            RowLayout {
                visible: rewards.tab === "market"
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
                visible: rewards.tab === "market"
                anchors.horizontalCenter: parent.horizontalCenter
                list: [["Feathers", "Feathers"], ["Themes", "Themes"], ["Boosts", "Boosts"], ["Family", "Family"]]
                current: rewards.cat
                onPicked: function (k) { rewards.cat = k }
            }
            Posters {
                id: shelf
                visible: rewards.tab === "market"
                Repeater {
                    model: rewards.tab === "market" ? S.items.filter(function (i) { return i.cat === rewards.cat }) : []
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

            // ---------- medals ----------
            Muted {
                visible: rewards.tab === "medals"
                width: parent.width
                text: S.badges.filter(function (m) { return m.got }).length + " of " + S.badges.length + " medals. Each one puts coins in your chest."
            }
            Flow {
                visible: rewards.tab === "medals"
                width: parent.width
                spacing: 12
                Repeater {
                    model: rewards.tab === "medals" ? S.badges : []
                    Column {
                        width: 124
                        opacity: modelData.got ? 1 : 0.25
                        spacing: 4
                        Art { anchors.horizontalCenter: parent.horizontalCenter; size: 116; source: Theme.img("medal", modelData.medal, modelData.title) + (modelData.got ? "" : "/grey") }
                        Muted { width: parent.width; horizontalAlignment: Text.AlignHCenter; text: modelData.how; size: 12 }
                        Price { anchors.horizontalCenter: parent.horizontalCenter; cost: modelData.coins }
                    }
                }
            }
        }
    }

    Enter { id: turn; item: page; rise: 16; from: 1; time: 450 }
    onTabChanged: turn.go()
}
