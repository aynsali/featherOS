// The laptop, small.
import QtQuick
import "."

HomePiece {
    id: hm
    radius: height / 2
    press: false
    readonly property var now: M.perf || ({cpu: 0, mem: 0, temp: -1})
    Column {
        anchors.centerIn: parent; spacing: 2
        Label { anchors.horizontalCenter: parent.horizontalCenter; text: "CPU " + hm.now.cpu + "%" + (hm.now.temp < 0 ? "" : "  ·  " + hm.now.temp + "°"); size: 12; font.weight: Font.DemiBold; color: hm.now.cpu > 85 ? Reward.quest.bar : Reward.surface.text }
        Label { anchors.horizontalCenter: parent.horizontalCenter; text: "Memory " + hm.now.mem + "%"; size: 12; color: hm.now.mem > 85 ? Reward.quest.bar : Reward.surface.text2 }
    }
}
