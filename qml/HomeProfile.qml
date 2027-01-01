// Who they are: portrait, rank and level, the coins, and the chest while something waits.
import QtQuick
import "."

HomePiece {
    id: hp
    readonly property var j: S.journey || ({})
    readonly property var mine: j.profile || ({frame: "plain", avatar: "robin"})
    readonly property int waiting: (S.ready || []).length
    readonly property var chests: S.chests || []
    readonly property string best: ["gem", "gold", "silver", "wood"].filter(function (t) { return hp.chests.some(function (c) { return c.tier === t }) })[0] || ""
    says: "Feather: your profile"
    onClicked: sh.open("rewards")
    Image { x: 20; y: 24; width: 84; height: 84; sourceSize: Qt.size(84, 84); source: Theme.img("avatar", hp.mine.avatar || "robin", hp.mine.frame || "plain") }
    Label { x: 120; y: 28; width: parent.width - x - 16; text: M.userName || ""; size: 16; color: Reward.surface.text2; elide: Text.ElideRight; wrapMode: Text.NoWrap }
    Label { x: 120; y: 50; text: "Level " + S.level; size: Reward.text.statNumber; font.weight: Font.Bold; color: Reward.surface.text }
    Row {
        x: 116; y: 86; spacing: 6
        BadgeFrame { size: 26; material: Theme.tierOf(S.rank_i) }
        Label { anchors.verticalCenter: parent.verticalCenter; width: Math.min(implicitWidth, hp.width - 162); text: S.rank || ""; size: 13; color: Reward.surface.text; elide: Text.ElideRight; wrapMode: Text.NoWrap }
    }
    RewardBar { x: 20; y: 128; width: parent.width - 40; meaning: "xp"; value: (S.xp - S.xp_from) / Math.max(1, S.xp_to - S.xp_from); track: Reward.surface.raised }
    Label { x: 20; y: 144; text: Math.max(0, S.xp_to - S.xp) + " XP to level " + (S.level + 1); size: 13; color: Reward.surface.text2 }
    Row {
        x: 20; y: parent.height - 62; spacing: 8
        Repeater {
            id: purse
            model: hp.waiting > 0 || hp.best ? ["g", "s"] : ["g", "s", "b"]
            CoinCounter { kind: modelData; value: (S.wallet || {})[modelData] || 0; anchors.verticalCenter: parent.verticalCenter }
        }
    }
    RewardButton { id: take; visible: hp.waiting > 0 || hp.best !== ""; tier: hp.best; label: hp.best ? "Open" : "Claim"; count: hp.chests.length; height: 46; anchors.right: parent.right; anchors.rightMargin: 18; y: parent.height - 64
        onClicked: hp.best ? sh.open("rewards", "chests") : burst.claim(take, purse) }
    CoinBurst { id: burst }
}
