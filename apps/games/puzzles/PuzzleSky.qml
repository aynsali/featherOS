// The Day & Night board: a square turns into a piece of day or a piece of night as it is filled.
import QtQuick
import FeatherUI 1.0

Item {
    id: board
    property var game: null
    property int over: -1
    property int cursor: -1
    property int pad: 8
    readonly property var puzzle: game && game.puzzle && game.puzzle.links ? game.puzzle : null
    readonly property int n: puzzle ? puzzle.n : 6
    readonly property int rows: puzzle ? puzzle.rows || n : 6
    readonly property int cell: Math.floor((width - 2 * pad) / n)
    readonly property int gap: Math.max(2, Math.round(cell * 0.045))
    readonly property color under: Theme.light ? Theme.line2 : Theme.mix(Theme.s1, "#000000", 0.45)
    width: 100; height: 100
    function px(i) { return pad + i % n * cell }
    function py(i) { return pad + Math.floor(i / n) * cell }

    Rectangle { width: board.n * board.cell + 2 * board.pad; height: board.rows * board.cell + 2 * board.pad; radius: 26; color: board.under; }
    Repeater {
        model: board.puzzle ? board.n * board.rows : 0
        Item {
            id: spot
            required property int index
            readonly property int value: board.game && board.game.cells.length > index ? board.game.cells[index] : 0
            readonly property bool given: !!board.puzzle && board.puzzle.given[index] > 0
            readonly property bool wrong: !!(board.game && board.game.bad[index])
            readonly property bool refused: !!board.game && board.game.refused === index
            x: board.px(index) + board.gap; y: board.py(index) + board.gap
            width: board.cell - 2 * board.gap; height: width
            Rectangle {
                id: tile
                anchors.fill: parent
                radius: Math.round(width * 0.2)
                color: spot.value > 0 ? "transparent" : Theme.light ? "#ffffff" : Theme.s3
                PuzzlePic { visible: spot.value > 0; size: parent.width; name: spot.value === 1 ? "tile-day" : spot.value === 2 ? "tile-night" : "" }
                Rectangle { visible: spot.wrong; anchors.fill: parent; radius: parent.radius; color: "#b3152b"; opacity: 0.66 }
                Rectangle { visible: spot.wrong; anchors.fill: parent; radius: parent.radius; color: "transparent"; border.width: 4; border.color: "#ff6b78" }
                PuzzlePic { id: pic; visible: spot.value > 0; anchors.centerIn: parent; size: Math.round(parent.width * 0.86); name: spot.value === 1 ? "sun" : spot.value === 2 ? "moon" : "" }
                Rectangle { visible: spot.given; x: Math.round(tile.width * 0.09); y: x; width: 2 * Math.max(3, Math.round(tile.width * 0.045)); height: width; radius: width / 2; color: "#ffffff"; opacity: 0.85 }   // a pin: this one stays
            }
            NumberAnimation { id: pop; target: pic; property: "scale"; from: 0.5; to: 1; duration: 190; easing.type: Easing.OutBack; easing.overshoot: 2.2 }
            SequentialAnimation {
                id: shake
                NumberAnimation { target: pic; property: "rotation"; to: -10; duration: 55 }
                NumberAnimation { target: pic; property: "rotation"; to: 9; duration: 80 }
                NumberAnimation { target: pic; property: "rotation"; to: 0; duration: 80 }
            }
            onValueChanged: if (value > 0 && !Reward.calm) pop.restart(); else { pop.stop(); pic.scale = 1 }
            onWrongChanged: if (wrong && !Reward.calm) shake.restart()
            onRefusedChanged: if (refused && !Reward.calm) shake.restart()
            SequentialAnimation {   // the end: a wave from the top left corner
                id: wave
                PauseAnimation { duration: 60 + (spot.index % board.n + Math.floor(spot.index / board.n)) * 62 }
                NumberAnimation { target: tile; property: "scale"; to: 0.84; duration: 90 }
                NumberAnimation { target: tile; property: "scale"; to: 1; duration: 280; easing.type: Easing.OutBack; easing.overshoot: 3 }
            }
            Connections { target: board.game; function onWonChanged() { if (board.game.won && !Reward.calm) wave.restart() } }
        }
    }
    // the signs between neighbours
    Repeater {
        model: board.puzzle ? board.puzzle.links : []
        Rectangle {
            required property var modelData
            readonly property bool broken: !!board.game && !!board.game.cells[modelData[0]] && !!board.game.cells[modelData[1]] && !!board.game.bad[modelData[0]] && !!board.game.bad[modelData[1]] &&
                                           (board.game.cells[modelData[0]] === board.game.cells[modelData[1]]) !== modelData[2]
            x: (board.px(modelData[0]) + board.px(modelData[1]) + board.cell) / 2 - width / 2
            y: (board.py(modelData[0]) + board.py(modelData[1]) + board.cell) / 2 - height / 2
            width: Math.max(16, Math.round(board.cell * 0.3)); height: width; radius: width / 2
            color: broken ? "#e5484d" : "#ffffff"
            border.width: Math.max(2, board.cell * 0.035); border.color: board.under
            Repeater {
                model: 2
                Rectangle {
                    required property int index
                    readonly property bool same: parent.modelData[2]
                    anchors.centerIn: parent; anchors.verticalCenterOffset: same ? (index ? 1 : -1) * parent.width * 0.12 : 0
                    width: parent.width * (same ? 0.44 : 0.52); height: Math.max(2, parent.width * 0.12); radius: height / 2; rotation: same ? 0 : index ? 45 : -45
                    color: parent.broken ? "#ffffff" : "#1c2a5c"; antialiasing: true
                }
            }
        }
    }
    component Mark: Rectangle {
        property int at: 0
        x: board.px(at) + board.gap - 1; y: board.py(at) + board.gap - 1; width: board.cell - 2 * board.gap + 2; height: width; radius: width * 0.21; color: "transparent"
    }
    Repeater { model: board.game && board.game.hint ? board.game.hint.because : []; Mark { required property int modelData; at: modelData; border.width: 3; border.color: Theme.light ? "#8a5a00" : "#ffe7a6"; opacity: 0.75 } }
    Repeater {
        model: board.game && board.game.hint ? board.game.hint.cells : []
        Mark { required property int modelData; at: modelData; border.width: 4; border.color: board.game.hint && board.game.hint.wrong ? "#ff6b78" : "#f5bd2e"; color: board.game.hint && board.game.hint.wrong ? "#50e5484d" : "#55f5bd2e" }
    }
    Mark { visible: board.over >= 0 && board.cursor < 0; at: Math.max(0, board.over); color: "#ffffff"; opacity: Theme.light ? 0.35 : 0.1 }
    Mark { visible: board.cursor >= 0; at: Math.max(0, board.cursor); border.width: 4; border.color: Theme.light ? "#1a2c48" : "#ffffff" }
}
