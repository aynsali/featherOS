// Today's quests as one number and the next thing to do.
import QtQuick
import "."

HomePiece {
    id: hq
    readonly property var all: S.daily_quests || []
    readonly property var open: all.filter(function (q) { return !q.done }).concat((S.quests || []).filter(function (q) { return q.status !== "done" }))
    readonly property int done: all.filter(function (q) { return q.done }).length
    readonly property var c: open.length === 0 && all.length > 0 ? Reward.done : Reward.quest
    says: "Quests: " + done + " of " + all.length + " done today"
    onClicked: sh.open("rewards", "quests")
    Rectangle {
        x: 22; y: 22; width: 48; height: 48; radius: 17; color: hq.c.fill
        Gl { anchors.centerIn: parent; size: 26; name: hq.open.length ? "target" : "check"; color: hq.c.onFill }
    }
    Label { x: 84; y: 26; text: hq.done + " of " + hq.all.length; size: Reward.text.statNumber; font.weight: Font.Bold; color: hq.c.bar }
    Label { anchors.right: parent.right; anchors.rightMargin: 22; y: 36; text: "quests"; size: 12; color: Reward.surface.text2 }
    Label { x: 22; y: parent.height - 56; width: parent.width - 44; text: hq.open.length ? hq.open[0].title : "All done today"; size: 15; font.weight: Font.DemiBold; color: Reward.surface.text; elide: Text.ElideRight; wrapMode: Text.NoWrap }
    RewardBar { x: 22; y: parent.height - 24; width: parent.width - 44; meaning: hq.open.length ? "quest" : "done"; thick: Reward.progress.barSmall; value: hq.done / Math.max(1, hq.all.length); track: Reward.surface.raised }
}
