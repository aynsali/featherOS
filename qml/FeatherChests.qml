// The chest room: what is waiting to be opened, and how each kind is earned.
import QtQuick
import "."

Column {
    id: room
    spacing: 14
    signal open(var chest)
    readonly property var order: ["gem", "gold", "silver", "wood"]
    readonly property var names: ({wood: "Wooden chest", silver: "Silver chest", gold: "Gold chest", gem: "Gem chest"})
    readonly property var how: ({wood: "Finish all of today's quests", silver: "Finish all of this week's quests", gold: "Move up a league", gem: "Finish your season's goal"})
    readonly property var waiting: (S.chests || []).slice().sort(function (a, b) { return room.order.indexOf(a.tier) - room.order.indexOf(b.tier) })
    function holds(c, xp, pass) {
        var out = []
        if (c.g) out.push(c.g + " gold")
        if (c.s) out.push(c.s + " silver")
        if (c.b) out.push(c.b + " bronze")
        if (xp) out.push(xp + " XP")
        if (pass) out.push(pass + " minute game pass")
        return out.join(" · ")
    }

    Label { text: room.waiting.length ? "Waiting for you" : "No chest is waiting"; size: 18; font.weight: Font.Bold; color: Reward.surface.text }
    Flow {
        width: parent.width; spacing: 12; visible: room.waiting.length > 0
        Repeater {
            model: room.waiting
            Rectangle {
                id: box
                required property var modelData
                width: 236; height: 268; radius: 24; color: Reward.surface.card; border.width: 1; border.color: Reward.surface.line
                ChestArt { anchors.horizontalCenter: parent.horizontalCenter; y: 6; width: 138; tier: box.modelData.tier }
                Label { y: 146; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: room.names[box.modelData.tier]; size: 16; font.weight: Font.Bold; color: Reward.surface.text }
                Label { x: 12; y: 170; width: parent.width - 24; height: 30; horizontalAlignment: Text.AlignHCenter; text: box.modelData.why; size: 11; color: Reward.surface.text2; wrapMode: Text.WordWrap; maximumLineCount: 2; elide: Text.ElideRight }
                GameButton { anchors.horizontalCenter: parent.horizontalCenter; y: 208; meaning: "coin"; icon: "gift"; label: "Open"; onClicked: room.open(box.modelData) }
            }
        }
    }

    Label { text: "How to earn each one"; size: 18; font.weight: Font.Bold; color: Reward.surface.text }
    Repeater {
        model: ["wood", "silver", "gold", "gem"]
        Rectangle {
            id: row
            required property var modelData
            readonly property var inside: (S.chest_inside || {})[modelData] || ({g: 0, s: 0, b: 0, xp: 0, pass: 0})
            width: room.width; height: 84; radius: 20; color: Reward.surface.card; border.width: 1; border.color: Reward.surface.line
            ChestArt { x: 14; anchors.verticalCenter: parent.verticalCenter; width: 72; tier: row.modelData }
            Column {
                x: 102; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 118; spacing: 4
                Label { width: parent.width; text: room.names[row.modelData] + " · " + room.how[row.modelData]; size: 15; font.weight: Font.DemiBold; color: Reward.surface.text; elide: Text.ElideRight }
                Label { width: parent.width; text: "Inside: " + (room.holds(row.inside, row.inside.xp, row.inside.pass) || "nothing yet"); size: 12; color: Reward.surface.text2; elide: Text.ElideRight }
            }
        }
    }
    Label { width: parent.width; text: "Chests are earned, never bought. Your parent chooses what is inside."; size: 12; color: Reward.surface.text2; wrapMode: Text.WordWrap }
}
