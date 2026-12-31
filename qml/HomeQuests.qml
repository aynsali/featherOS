// Today's quests, and the ones a parent set.
import QtQuick
import "."

Card {
    id: quests
    glass: true
    height: Math.max(list.height, mine.height) + 68
    Label { x: 20; y: 18; text: "Today's quests"; size: 16; font.weight: Font.DemiBold }
    Cta { small: true; ghost: true; label: "Arena"; x: parent.width / 2 - width - 17; y: 10; onClicked: sh.open("arena") }
    Column {
        id: list
        x: 20; y: 50
        width: parent.width / 2 - 34
        spacing: 8
        Repeater {
            model: S.daily_quests
            Rectangle {
                width: list.width
                height: 52
                radius: 16
                color: Theme.s2
                Label { x: 12; y: 9; width: parent.width - 56; text: modelData.title; font.weight: Font.DemiBold; size: 14; elide: Text.ElideRight }
                Bar { x: 12; y: 37; width: parent.width - 78; value: modelData.have / modelData.need }
                Gl { visible: modelData.done; anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter; name: "check"; color: Theme.accent }
                Muted { visible: !modelData.done; anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter; text: modelData.have + "/" + modelData.need }
            }
        }
        Muted { width: parent.width; size: 12.5; text: S.big_chest ? "All three done. A gold coin is in your chest." : "Each gives 2 silver. All three give 1 gold." }
    }
    Label { x: parent.width / 2 + 7; y: 18; text: "From your parent"; size: 16; font.weight: Font.DemiBold }
    Column {
        id: mine
        x: parent.width / 2 + 7; y: 50
        width: parent.width / 2 - 27
        spacing: 8
        Repeater {
            id: rows
            model: (S.quests || []).filter(function (q) { return q.status !== "done" }).slice(0, 4)
            Rectangle {
                width: mine.width
                height: info.height + 18
                radius: 16
                color: Theme.s2
                Column {
                    id: info
                    x: 12; y: 9
                    width: parent.width - 100
                    Label { width: parent.width; text: modelData.title; size: 14; font.weight: Font.DemiBold; wrapMode: Text.Wrap }
                    Muted { width: parent.width; size: 12; text: (modelData.detail ? modelData.detail + " · " : "") + "+" + modelData.xp + " XP" }
                }
                Cta { visible: modelData.status === "open"; small: true; label: "Done"; anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter; onClicked: Theme.act("quest_done", {id: modelData.id}) }
                Muted { visible: modelData.status !== "open"; anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter; text: "Waiting" }
            }
        }
        Muted { visible: rows.count === 0; text: "Nothing right now." }
    }
}
