// Today's three rings.
import QtQuick
import "."

Card {
    id: r
    glass: true
    readonly property var rows: [[Theme.accent, S.today_xp + "/" + S.goal_xp, "XP", S.today_xp / Math.max(1, S.goal_xp)],
        [Theme.lesson, Math.min(1, S.today_lessons) + "/1", "Lesson", S.today_lessons], [Theme.streak, (S.read ? 1 : 0) + "/1", "Reading", S.read ? 1 : 0]]
    readonly property int closed: rows.filter(function (x) { return x[3] >= 1 }).length
    Label { x: 20; y: 18; text: "Today's rings"; size: 16; font.weight: Font.DemiBold }
    Muted { anchors.right: parent.right; anchors.rightMargin: 20; y: 20; text: r.closed + " of 3 closed"; size: 13 }
    Item {
        y: 48
        width: parent.width
        height: parent.height - y - 128
        Item {
            width: 200; height: 200
            anchors.centerIn: parent
            scale: Math.max(0.3, Math.min(parent.width - 40, parent.height) / 200)
            Repeater {
                model: 3
                Ring { radius_: 86 - index * 23; thick: 19; colour: r.rows[index][0]; value: r.rows[index][3] }
            }
            Emblem { size: 42; anchors.centerIn: parent }
        }
    }
    Row {
        x: 20
        anchors.bottom: claim.top; anchors.bottomMargin: 12
        width: parent.width - 40
        Repeater {
            model: r.rows
            Column {
                width: parent.width / 3
                Label { anchors.horizontalCenter: parent.horizontalCenter; text: modelData[1]; size: 19; tight: -0.02; font.weight: Font.DemiBold; color: modelData[0] }
                Muted { anchors.horizontalCenter: parent.horizontalCenter; text: modelData[2]; size: 12 }
            }
        }
    }
    Cta {
        id: claim
        x: 20; width: parent.width - 40; height: 48
        anchors.bottom: parent.bottom; anchors.bottomMargin: 18
        ghost: !S.ready.length
        label: S.ready.length ? "Claim your coins" : "Rewards and quests"
        onClicked: S.ready.length ? Theme.claim() : sh.open("rewards")
    }
}
