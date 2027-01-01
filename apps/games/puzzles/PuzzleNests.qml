// The Nests board: ground in seven colours, twigs on the squares that are ruled out, and a nest with an egg.
// An egg that breaks a rule gets a crack, so it can be told without colour. At the end they hatch.
import QtQuick
import FeatherUI 1.0

Item {
    id: board
    property var game: null
    property int over: -1
    property int cursor: -1
    property int pad: 8
    readonly property int n: game && game.puzzle && game.puzzle.region ? game.puzzle.n : 7
    readonly property int cell: Math.floor((width - 2 * pad) / n)
    readonly property var region: game && game.puzzle && game.puzzle.region ? game.puzzle.region : []
    // yellow, green, blue, red, orange, mint and grey: the same names the hints use
    readonly property var ground: Theme.light ? ["#f7dc7e", "#a9d98d", "#8fc6f2", "#f39a95", "#f6b56b", "#8fe0cd", "#c3ccd8"]
                                              : ["#d3b04a", "#6fab5c", "#4c8fc9", "#c9605f", "#d1853c", "#3fa793", "#7d8b9e"]
    width: 100; height: 100

    Rectangle { width: board.n * board.cell + 2 * board.pad; height: width; radius: 26; color: Theme.light ? "#4b3a2a" : "#1f1813" }
    Canvas {   // drawn once for each board and size
        id: soil
        x: board.pad; y: board.pad
        width: board.n * board.cell; height: width
        readonly property string key: board.region.join("") + width + Theme.light
        onKeyChanged: requestPaint()
        onPaint: {
            var g = getContext("2d"), s = board.cell, n = board.n, gap = 1.5, r = Math.max(8, s * 0.2), R = board.region
            g.reset()
            if (!R.length) return
            function at(row, col) { return row < 0 || col < 0 || row >= n || col >= n ? -1 : R[row * n + col] }
            for (var row = 0; row < n; row++)
                for (var col = 0; col < n; col++) {
                    var me = at(row, col), up = at(row - 1, col) === me, down = at(row + 1, col) === me, lt = at(row, col - 1) === me, rt = at(row, col + 1) === me
                    var x1 = col * s + (lt ? -0.5 : gap), y1 = row * s + (up ? -0.5 : gap), x2 = (col + 1) * s + (rt ? 0.5 : -gap), y2 = (row + 1) * s + (down ? 0.5 : -gap)
                    g.fillStyle = board.ground[me]
                    g.beginPath()
                    // round where the patch ends on both sides, a small notch where another patch comes to an inner corner
                    function corner(cx, cy, dx, dy, side1, side2, diag, turn) {
                        if (!side1 && !side2) { if (turn) { g.lineTo(cx, cy + dy * r); g.quadraticCurveTo(cx, cy, cx + dx * r, cy) } else { g.lineTo(cx + dx * r, cy); g.quadraticCurveTo(cx, cy, cx, cy + dy * r) } }
                        else if (side1 && side2 && !diag) { var k = gap + 3; if (turn) { g.lineTo(cx, cy + dy * k); g.quadraticCurveTo(cx + dx * gap, cy + dy * gap, cx + dx * k, cy) } else { g.lineTo(cx + dx * k, cy); g.quadraticCurveTo(cx + dx * gap, cy + dy * gap, cx, cy + dy * k) } }
                        else g.lineTo(cx, cy)
                    }
                    g.moveTo((x1 + x2) / 2, y1)
                    corner(x2, y1, -1, 1, up, rt, at(row - 1, col + 1) === me, false)
                    corner(x2, y2, -1, -1, down, rt, at(row + 1, col + 1) === me, true)
                    corner(x1, y2, 1, -1, down, lt, at(row + 1, col - 1) === me, false)
                    corner(x1, y1, 1, 1, up, lt, at(row - 1, col - 1) === me, true)
                    g.closePath(); g.fill()
                }
            // faint seams between the squares of one patch
            g.strokeStyle = Theme.light ? "rgba(60,40,20,0.16)" : "rgba(0,0,0,0.22)"; g.lineWidth = 1.5; g.lineCap = "round"
            g.beginPath()
            for (row = 0; row < n; row++)
                for (col = 0; col < n; col++) {
                    if (at(row, col) === at(row, col + 1)) { g.moveTo((col + 1) * s, row * s + 9); g.lineTo((col + 1) * s, (row + 1) * s - 9) }
                    if (at(row, col) === at(row + 1, col)) { g.moveTo(col * s + 9, (row + 1) * s); g.lineTo((col + 1) * s - 9, (row + 1) * s) }
                }
            g.stroke()
        }
    }
    // the squares a hint speaks of: the reason faintly, the ones to change clearly
    Repeater {
        model: board.game && board.game.hint ? board.game.hint.because : []
        Rectangle { required property int modelData; x: board.pad + modelData % board.n * board.cell + 4; y: board.pad + Math.floor(modelData / board.n) * board.cell + 4; width: board.cell - 8; height: width; radius: board.cell * 0.2; color: "#ffffff"; opacity: 0.34 }
    }
    Repeater {
        model: board.game && board.game.hint ? board.game.hint.cells : []
        Rectangle {
            required property int modelData
            x: board.pad + modelData % board.n * board.cell + 4; y: board.pad + Math.floor(modelData / board.n) * board.cell + 4; width: board.cell - 8; height: width; radius: board.cell * 0.2
            color: board.game.hint && board.game.hint.wrong ? "#70e5484d" : "#90fff3c4"; border.width: 4; border.color: board.game.hint && board.game.hint.wrong ? "#b3262e" : Theme.light ? "#7a4a00" : "#fff6d6"
        }
    }
    Rectangle {   // under the pointer
        visible: board.over >= 0 && board.cursor < 0
        x: board.pad + Math.max(0, board.over) % board.n * board.cell + 4; y: board.pad + Math.floor(Math.max(0, board.over) / board.n) * board.cell + 4
        width: board.cell - 8; height: width; radius: board.cell * 0.2; color: "#ffffff"; opacity: 0.2
    }
    Repeater {
        model: board.n * board.n
        Item {
            id: spot
            required property int index
            readonly property int value: board.game && board.game.cells.length > index ? board.game.cells[index] : 0
            readonly property bool wrong: !!(board.game && board.game.bad[index])
            readonly property bool refused: !!board.game && board.game.refused === index
            property bool waiting: false      // the board is solved, and this one is still to hatch
            readonly property bool out: !!board.game && board.game.won && !waiting
            x: board.pad + index % board.n * board.cell; y: board.pad + Math.floor(index / board.n) * board.cell
            width: board.cell; height: board.cell
            Rectangle { visible: spot.wrong; anchors.centerIn: parent; width: board.cell - 10; height: width; radius: board.cell * 0.2; color: "#6b0d1c"; opacity: 0.62 }
            PuzzlePic {
                id: pic
                anchors.centerIn: parent
                size: Math.round(board.cell * (spot.value === 1 ? 0.62 : 0.94))
                name: spot.value === 1 ? "twigs" : spot.value === 2 ? (spot.out ? "chick" : spot.wrong ? "egg-cracked" : "egg") : ""
                visible: spot.value > 0
                opacity: spot.value === 1 ? 0.8 : 1
            }
            NumberAnimation { id: pop; target: pic; property: "scale"; from: 0.55; to: 1; duration: 190; easing.type: Easing.OutBack; easing.overshoot: 2.4 }
            SequentialAnimation {
                id: shake
                NumberAnimation { target: pic; property: "rotation"; to: -9; duration: 55 }
                NumberAnimation { target: pic; property: "rotation"; to: 8; duration: 80 }
                NumberAnimation { target: pic; property: "rotation"; to: 0; duration: 80 }
            }
            onValueChanged: if (value > 0 && !Reward.calm) pop.restart(); else { pop.stop(); pic.scale = 1 }
            onWrongChanged: if (wrong && !Reward.calm) shake.restart()
            SequentialAnimation {   // the end: one after the other, from the top row down
                id: hatch
                PauseAnimation { duration: 120 + Math.floor(spot.index / board.n) * 90 }
                NumberAnimation { target: pic; property: "scale"; to: 0.86; duration: 80 }
                ScriptAction { script: spot.waiting = false }
                NumberAnimation { target: pic; property: "scale"; to: 1; duration: 260; easing.type: Easing.OutBack; easing.overshoot: 3 }
            }
            Connections {
                target: board.game
                function onWonChanged() { spot.waiting = false; if (board.game.won && board.game.puzzle && spot.value === 2 && !Reward.calm) { spot.waiting = true; hatch.restart() } else hatch.stop() }
            }
        }
    }
    onGameChanged: soil.requestPaint()
    Rectangle {   // where the arrow keys are
        visible: board.cursor >= 0
        x: board.pad + Math.max(0, board.cursor) % board.n * board.cell + 2; y: board.pad + Math.floor(Math.max(0, board.cursor) / board.n) * board.cell + 2
        width: board.cell - 4; height: width; radius: board.cell * 0.22; color: "transparent"; border.width: 4; border.color: Theme.light ? "#1a2c48" : "#ffffff"
    }
}
