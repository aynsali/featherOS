// Who they are: portrait, level and status, and what they have of each coin. What waits to be taken has its own
// piece underneath (HomeClaim); while nothing waits, this one is taller and shows the badge that is nearest.
import QtQuick
import "."

HomePiece {
    id: hp
    readonly property var j: S.journey || ({})
    readonly property var mine: j.profile || ({frame: "plain", avatar: "robin"})
    property var held: null          // the totals to go on showing while a chest is being opened
    property alias purse: purse
    readonly property bool tall: height > 250 * u
    readonly property real spare: Math.max(0, height - (tall ? 262 : 176) * u)     // shared out between the lines
    readonly property var near: {
        var best = null, most = -1
        ;(S.trophies || []).forEach(function (t) { var k = t.next > t.from ? (t.value - t.from) / (t.next - t.from) : 0; if (t.next && t.value < t.next && k > most) { most = k; best = t } })
        return best
    }
    readonly property int edge: Math.round(20 * u)
    says: "Feather: your profile"
    onClicked: sh.open("rewards")
    Image { id: face; x: hp.edge - Math.round(4 * hp.u); y: Math.round(14 * hp.u + hp.spare * 0.22); width: Math.round(78 * hp.u); height: width; sourceSize: Qt.size(width, width); source: Theme.img("avatar", hp.mine.avatar || "robin", hp.mine.frame || "plain") }
    Column {
        x: face.x + face.width + Math.round(14 * hp.u); anchors.verticalCenter: face.verticalCenter
        width: parent.width - x - hp.edge; spacing: Math.round(2 * hp.u)
        Label { width: parent.width; text: "Level " + S.level; size: 24 * hp.u; font.weight: Font.Bold; color: Theme.wText; elide: Text.ElideRight }
        Row {
            spacing: Math.round(6 * hp.u)
            Pic { size: Math.round(24 * hp.u); name: "status/" + ("0" + Math.min(35, S.rank_i || 0)).slice(-2) }
            Label { anchors.verticalCenter: parent.verticalCenter; width: Math.min(implicitWidth, parent.parent.width - Math.round(30 * hp.u)); text: S.rank || ""; size: 14 * hp.u; color: Theme.wText2; elide: Text.ElideRight; wrapMode: Text.NoWrap }
        }
    }
    Label { id: togo; anchors.right: parent.right; anchors.rightMargin: hp.edge; anchors.verticalCenter: bar.verticalCenter; text: Math.max(0, S.xp_to - S.xp) + " XP to " + (S.level + 1); size: 13 * hp.u; color: Theme.losing ? "#ff6b6b" : Theme.wText2 }
    RewardBar { id: bar; x: hp.edge; y: Math.round(104 * hp.u + hp.spare * 0.5); width: togo.x - x - Math.round(12 * hp.u); thick: Math.round(12 * hp.u); meaning: "xp"; value: (S.xp - S.xp_from) / Math.max(1, S.xp_to - S.xp_from); track: Theme.wTrack }
    Row {   // always all three; drawn a little smaller if the totals ever get too long for the card
        id: coins
        x: hp.edge; y: Math.round(128 * hp.u + hp.spare * 0.75); spacing: Math.round(8 * hp.u)
        transformOrigin: Item.Left
        scale: Math.min(hp.u, (hp.width - 2 * hp.edge) / Math.max(1, width))
        Repeater {
            id: purse
            model: ["g", "s", "b"]
            CoinCounter { kind: modelData; value: (hp.held || S.wallet || {})[modelData] || 0; anchors.verticalCenter: parent.verticalCenter }
        }
    }
    Item {
        visible: hp.tall && !!hp.near
        x: hp.edge; width: parent.width - 2 * x; height: Math.round(70 * hp.u); y: parent.height - height - Math.round(14 * hp.u)
        Rectangle { width: parent.width; height: 1; color: Theme.wTrack }
        BadgeFrame { id: bf; anchors.verticalCenter: parent.verticalCenter; anchors.verticalCenterOffset: Math.round(6 * hp.u); size: Math.round(44 * hp.u); material: ["bronze", "silver", "gold", "sapphire", "emerald", "diamond", "ultimate"][Math.min(6, hp.near ? hp.near.level : 0)] }
        Column {
            x: bf.width + Math.round(12 * hp.u); anchors.verticalCenter: bf.verticalCenter; width: parent.width - x
            Label { width: parent.width; text: hp.near ? hp.near.title : ""; size: 15 * hp.u; font.weight: Font.DemiBold; color: Theme.wText; elide: Text.ElideRight; wrapMode: Text.NoWrap }
            Label { width: parent.width; text: hp.near ? hp.near.next - hp.near.value + (hp.near.level ? " more for the next badge" : " more for your first badge") : ""; size: 13 * hp.u; color: Theme.wText2; elide: Text.ElideRight; wrapMode: Text.NoWrap }
        }
    }
}
