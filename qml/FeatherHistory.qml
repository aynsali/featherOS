// What was earned, bought, used and given, newest first.
import QtQuick
import "."

Column {
    id: hist
    spacing: 4
    readonly property var rows: (S.journey || {}).history || []
    Muted { visible: hist.rows.length === 0; text: "Nothing yet. Finish a lesson and it shows here." }
    Repeater {
        model: hist.rows
        Rectangle {
            width: hist.width; height: 52
            radius: 6
            color: Theme.s1
            Column {
                x: 16; anchors.verticalCenter: parent.verticalCenter; width: parent.width - x - right.width - 30
                Label { width: parent.width; text: modelData.what; size: 13; font.weight: Font.Medium; elide: Text.ElideRight }
                Muted { size: 11; text: Qt.formatDateTime(new Date(modelData.at * 1000), "d MMM, h:mm ap") }
            }
            Row {
                id: right
                anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; spacing: 10
                readonly property var coins: modelData.coins || ({})
                Label { visible: !!modelData.xp; anchors.verticalCenter: parent.verticalCenter; text: "+" + modelData.xp + " XP"; size: 13; font.weight: Font.DemiBold; color: Theme.accent }
                Repeater {
                    model: ["g", "s", "b"]
                    Row {
                        visible: !!right.coins[modelData]
                        spacing: 4
                        Label { anchors.verticalCenter: parent.verticalCenter; size: 13; text: (right.coins[modelData] > 0 ? "+" : "") + (right.coins[modelData] || 0) }
                        Coin { kind: modelData; size: 18 }
                    }
                }
            }
        }
    }
}
