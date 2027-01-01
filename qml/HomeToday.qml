// Today in three facts: screen time left, the quests (or the boost while it runs) and the days in a row.
import QtQuick
import "."

HomePiece {
    id: ht
    press: false
    property bool boosts: true         // off while the large piece shows the boost itself
    readonly property int pad: Math.round(10 * u)
    readonly property var parts: [0.35, 0.385, 0.265]
    readonly property real room: width - 2 * pad
    readonly property real cellH: height - 2 * pad
    function hours(s) { s = Math.max(0, s); var h = Math.floor(s / 3600), m = Math.floor(s % 3600 / 60); return h && m ? h + " h " + m + " min" : h ? h + (h === 1 ? " hour" : " hours") : m + " min" }
    // by the day, and by the week once a parent has set a weekly most
    readonly property int remain: Math.max(0, S.limit - Math.floor(S.used / 60) * 60)
    readonly property bool weekly: !!S.maxima && S.maxima.screen_week_left >= 0
    readonly property int weekLeft: weekly ? S.maxima.screen_week_left : 0
    readonly property var all: S.daily_quests || []
    readonly property var open: all.filter(function (q) { return !q.done })
    readonly property int done: all.length - open.length
    readonly property var b: (S.journey || {}).boost || ({left: 0})

    HomeFact {
        u: ht.u; x: ht.pad; y: ht.pad; width: ht.room * ht.parts[0]; height: ht.cellH
        head: ht.hours(ht.remain); headInk: ht.remain < 900 ? Reward.quest.bar : Theme.wText
        line: ht.weekly ? "today · " + ht.hours(ht.weekLeft) + " left this week" : "left today"
        onClicked: sh.open("screentime")
        Ring {
            anchors.fill: parent; thick: Math.round(8 * ht.u); radius_: width / 2 - thick / 2
            colour: ht.remain < 900 ? Reward.quest.bar : Reward.token.bar; value: ht.remain / Math.max(1, S.limit)
        }
    }
    HomeFact {
        u: ht.u; x: ht.pad + ht.room * ht.parts[0]; y: ht.pad; width: ht.room * ht.parts[1]; height: ht.cellH
        readonly property bool boosts: ht.boosts && ht.b.left > 0
        head: boosts ? Math.floor(ht.b.left / 60) + ":" + ("0" + ht.b.left % 60).slice(-2) : !ht.all.length ? "No quests yet" : ht.open.length ? ht.done + " of " + ht.all.length + " quests" : "Quests done"
        line: boosts ? (ht.b.x && ht.b.x !== 2 ? ht.b.x + " times" : "double") + " XP left" : !ht.all.length ? "after the first lesson" : ht.open.length ? ht.open[0].title : "New ones tomorrow"
        onClicked: boosts ? sh.open("learn") : sh.open("rewards", "quests")
        Pic { visible: !parent.parent.boosts; size: parent.width; name: "thing/quest" }
        Image { visible: parent.parent.boosts; anchors.fill: parent; sourceSize: Qt.size(width, height); source: visible ? Theme.img("thing", "bolt") : "" }
    }
    HomeFact {
        u: ht.u; x: ht.pad + ht.room * (ht.parts[0] + ht.parts[1]); y: ht.pad; width: ht.room * ht.parts[2]; height: ht.cellH
        head: S.streak + (S.streak === 1 ? " day" : " days")
        line: S.streak_today ? "in a row" : "1 lesson to go"
        onClicked: sh.open("rewards", "profile")
        StreakFlame { anchors.horizontalCenter: parent.horizontalCenter; anchors.bottom: parent.bottom; height: parent.height; width: Math.round(height * 0.92); days: S.streak; lit: !!S.streak_today; onLitChanged: if (lit) pop() }
    }
}
