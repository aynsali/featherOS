// The games the parent has allowed. Puzzle games open beside the desktop; an action game gets the whole computer.
import QtQuick
import "."

Scroll {
    id: play
    spacing: 14
    property string asking: ""
    readonly property var all: S.games || []
    readonly property var puzzle: all.filter(function (g) { return g.tag === "puzzle" })
    readonly property var action: all.filter(function (g) { return g.tag === "action" })
    readonly property int minutes: Math.floor((S.game_left || 0) / 60)

    function start(g) {
        if (g.tag === "action" && asking !== g.id) { asking = g.id; return }
        asking = ""
        Theme.act("game_start", {id: g.id}, function () {})
    }

    Row {
        width: parent.width
        spacing: 10
        Label { text: "Games"; size: 24; tight: -0.025; font.weight: Font.DemiBold }
        Muted { anchors.baseline: parent.children[0].baseline; text: (S.game_left || 0) > 0 ? Theme.hm(S.game_left) + " of game time left" : "No game time left. Get some in Rewards." }
    }
    Muted { width: parent.width; visible: play.all.length === 0; text: "No games yet. Your parent installs them and adds them here." }

    Repeater {
        model: [["Puzzle games", "They open in a window.", play.puzzle], ["Action games", "Feather closes while you play, and comes back after. Super + Esc ends a game.", play.action]]
        Column {
            width: play.width
            spacing: 8
            visible: modelData[2].length > 0
            readonly property var rows: modelData[2]
            Label { text: modelData[0]; size: 17; font.weight: Font.DemiBold }
            Muted { width: parent.width; text: modelData[1]; size: 13 }
            Group {
                width: parent.width
                Repeater {
                    model: parent.parent.parent.rows
                    Cell {
                        width: parent.width
                        icon: "play"; tile: modelData.tag === "action" ? "#ff2d55" : "#af52de"
                        title: modelData.name
                        sub: play.asking === modelData.id ? "Press again to start. Other apps close, so save your work first." : ""
                        value: S.game_running === modelData.name ? "Open" : "Play"
                        last: index === parent.parent.parent.rows.length - 1
                        enabled: (S.game_left || 0) > 0 && !S.game_running
                        onClicked: play.start(modelData)
                    }
                }
            }
        }
    }
}
