// Widget: today's three goals as small dials, stacked in a pill.
import QtQuick
import "."

Card {
    id: goals
    radius: Math.min(width, height) / 2
    readonly property var list: [[Theme.accent, "XP", S.today_xp / Math.max(1, S.goal_xp), "star", S.today_xp + " of " + S.goal_xp + " XP"],
        [Theme.lesson, "Lesson", S.today_lessons, "book", Math.min(1, S.today_lessons) + " of 1 lesson"], [Theme.streak, "Reading", S.read ? 1 : 0, "doc", (S.read ? 1 : 0) + " of 1 reading"]]
    readonly property real cell: (height - 24) / 3
    Tap { anchors.fill: parent; ringRadius: goals.radius; Accessible.name: "Today: " + goals.list.map(function (g) { return g[4] }).join(", "); onClicked: sh.open("screentime") }
    Column {
        y: 12; width: parent.width
        Repeater {
            model: 3
            Item {
                width: goals.width; height: goals.cell
                readonly property var g: goals.list[index]
                Column {
                    anchors.centerIn: parent; spacing: 2
                    Item {
                        width: Math.min(52, goals.cell - 18); height: width; anchors.horizontalCenter: parent.horizontalCenter
                        Ring { anchors.fill: parent; radius_: width / 2 - 4; thick: 6; colour: g[0]; value: g[2] }
                        Gl { anchors.centerIn: parent; size: 17; name: g[2] >= 1 ? "check" : g[3]; color: g[2] >= 1 ? g[0] : Theme.text2 }
                    }
                    Muted { anchors.horizontalCenter: parent.horizontalCenter; text: g[1]; size: 10 }
                }
            }
        }
    }
}
