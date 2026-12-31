// One quest: what it counts, how far it is, and what it pays.
import QtQuick
import "."

Rectangle {
    id: row
    property var quest: ({title: "", metric: "", app: "any", have: 0, need: 1, done: false, xp: 0, coins: {}})
    readonly property var names: ({any: "", academic: "Academic", ilm: "Ilm", build: "Build", english: "English", arabic: "Arabic", typing: "Typing"})
    readonly property var icons: ({lessons: "book", stars3: "star", correct: "target", xp: "spark", days: "sun", balanced: "grid", apps: "grid", notes: "doc", classes: "play",
                                   checks: "check", exams: "cap", trials: "build", programs: "build", reading: "moon", beat: "chart"})
    height: 66
    radius: 18
    color: quest.done ? Theme.tint(Theme.accent, 0.14) : Theme.s2
    Rectangle {
        x: 12; anchors.verticalCenter: parent.verticalCenter
        width: 42; height: 42; radius: 14; color: row.quest.done ? Theme.accent : Theme.s3
        Gl { anchors.centerIn: parent; size: 20; name: row.quest.done ? "check" : row.icons[row.quest.metric] || "spark"; color: row.quest.done ? Theme.accentText : Theme.text }
    }
    Column {
        x: 66; anchors.verticalCenter: parent.verticalCenter
        width: parent.width - x - pay.width - 28
        spacing: 7
        Row {
            width: parent.width
            spacing: 8
            Label { width: Math.min(implicitWidth, parent.width - (tag.visible ? tag.width + 8 : 0)); text: row.quest.title; size: 14; font.weight: Font.Medium; elide: Text.ElideRight }
            Label { id: tag; visible: text !== ""; text: row.names[row.quest.app] || ""; size: 11; color: Theme.text3; anchors.verticalCenter: parent.verticalCenter }
        }
        Row {
            spacing: 8
            Bar { width: Math.max(40, row.width - 66 - pay.width - 84); implicitHeight: 9; radius: 5; anchors.verticalCenter: parent.verticalCenter; value: row.quest.have / Math.max(1, row.quest.need) }
            Label { text: row.quest.have + "/" + row.quest.need; size: 12; color: Theme.text2 }
        }
    }
    Column {
        id: pay
        anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter
        spacing: 3
        Price { anchors.right: parent.right; cost: row.quest.coins || ({}) }
        Label { visible: row.quest.xp > 0; anchors.right: parent.right; text: "+" + row.quest.xp + " XP"; size: 12; color: Theme.text2 }
    }
}
