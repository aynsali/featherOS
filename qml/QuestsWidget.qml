// Widget: today's quests, and the ones a parent set.
import QtQuick
import "."

Card {
    id: quests
    height: body.height + 28
    Column {
        id: body
        x: 12; y: 14; width: parent.width - 24
        spacing: 6
        Label { x: 4; text: "Today's quests"; size: 14; font.weight: Font.Medium }
        Repeater {
            model: S.daily_quests
            Rectangle {
                width: body.width; height: 46; radius: 14; color: Theme.s2
                Label { x: 12; y: 8; width: parent.width - 56; text: modelData.title; size: 13; elide: Text.ElideRight }
                Bar { x: 12; y: 32; width: parent.width - 68; implicitHeight: 4; value: modelData.have / modelData.need }
                Gl { visible: modelData.done; anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter; size: 16; name: "check"; color: Theme.accent }
                Muted { visible: !modelData.done; anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter; text: modelData.have + "/" + modelData.need; size: 12 }
            }
        }
        Label { visible: rows.count > 0; x: 4; topPadding: 6; text: "From your parent"; size: 14; font.weight: Font.Medium }
        Repeater {
            id: rows
            model: (S.quests || []).filter(function (q) { return q.status !== "done" }).slice(0, 3)
            Rectangle {
                width: body.width; height: info.height + 16; radius: 14; color: Theme.s2
                Column {
                    id: info
                    x: 12; y: 8; width: parent.width - 100
                    Label { width: parent.width; text: modelData.title; size: 13; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight }
                    Muted { width: parent.width; size: 11; elide: Text.ElideRight; wrapMode: Text.NoWrap; text: (modelData.detail ? modelData.detail + " · " : "") + "+" + modelData.xp + " XP" }
                }
                Cta { visible: modelData.status === "open"; small: true; label: "Done"; anchors.right: parent.right; anchors.rightMargin: 8; anchors.verticalCenter: parent.verticalCenter; onClicked: Theme.act("quest_done", {id: modelData.id}) }
                Muted { visible: modelData.status !== "open"; anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter; text: "Waiting"; size: 12 }
            }
        }
    }
}
