// The Flight Path board, seen from above: islands with numbers in the sea, clouds that close a way, and the
// hoopoe, which pulls the line behind it.
import QtQuick
import FeatherUI 1.0

Item {
    id: board
    property var game: null
    property int over: -1
    property int cursor: -1
    property int pad: 8
    readonly property var puzzle: game && game.puzzle && game.puzzle.marks ? game.puzzle : null
    readonly property var trail: game ? game.trail : []
    readonly property int n: puzzle ? puzzle.n : 6
    readonly property int cell: Math.floor((width - 2 * pad) / n)
    readonly property int reached: puzzle ? trail.filter(function (i) { return board.puzzle.marks[i] }).length : 0
    readonly property int first: { if (puzzle) for (var i in puzzle.marks) if (puzzle.marks[i] === 1) return Number(i); return 0 }
    property real t: 1               // how far the bird has come from the square before
    readonly property bool flying: t < 1
    property int lit: -1             // the light that runs along a finished line has come to this square
    property int beat: 1             // the wings: 1 wide, 2 and 3 raised
    property int was: 0
    width: 100; height: 100
    function cx(i) { return pad + (i % n + 0.5) * cell }
    function cy(i) { return pad + (Math.floor(i / n) + 0.5) * cell }

    // The line is made of small pieces, one for each square, so a move redraws two squares and not the board.
    // A piece is the side it comes in by, the side it leaves by, and whether the light is on it: "L", "LU", "LU*".
    readonly property var pieces: {
        var out = [], T = trail, last = T.length - (flying ? 2 : 1)
        for (var k = 0; k < T.length; k++) {
            var side = function (from, to) { return to === from + 1 ? "R" : to === from - 1 ? "L" : to > from ? "D" : "U" }
            out[T[k]] = (k > 0 && k <= last ? side(T[k], T[k - 1]) : "") + (k < last ? side(T[k], T[k + 1]) : "") + (k === 0 ? "o" : "") + (k <= lit ? "*" : "")
        }
        return out
    }
    onTrailChanged: {
        var longer = trail.length > was
        was = trail.length
        glide.stop()
        if (longer && trail.length > 1 && !Reward.calm) { t = 0; glide.restart(); flap.restart() } else t = 1
    }
    onPuzzleChanged: { glide.stop(); was = trail.length; lit = -1; t = 1 }
    NumberAnimation { id: glide; target: board; property: "t"; from: 0.15; to: 1; duration: 110; easing.type: Easing.OutQuad }
    SequentialAnimation {
        id: flap
        PropertyAction { target: board; property: "beat"; value: 2 } PauseAnimation { duration: 50 }
        PropertyAction { target: board; property: "beat"; value: 3 } PauseAnimation { duration: 60 }
        PropertyAction { target: board; property: "beat"; value: 2 } PauseAnimation { duration: 50 }
        PropertyAction { target: board; property: "beat"; value: 1 }
    }
    Connections { target: board.game; function onWonChanged() { if (board.game.won && board.puzzle && !Reward.calm) { shine.restart(); loop.restart() } } }
    SequentialAnimation {
        id: shine
        NumberAnimation { target: board; property: "lit"; from: 0; to: board.n * board.n; duration: 950; easing.type: Easing.InOutQuad }
        PropertyAction { target: board; property: "lit"; value: -1 }
    }
    SequentialAnimation {
        id: loop
        ParallelAnimation {
            SequentialAnimation { NumberAnimation { target: bird; property: "scale"; to: 1.35; duration: 400; easing.type: Easing.OutQuad } NumberAnimation { target: bird; property: "scale"; to: 1; duration: 450; easing.type: Easing.InQuad } }
            NumberAnimation { target: bird; property: "turn"; from: 0; to: 360; duration: 850; easing.type: Easing.InOutQuad }
            SequentialAnimation { loops: 4; PropertyAction { target: board; property: "beat"; value: 2 } PauseAnimation { duration: 65 } PropertyAction { target: board; property: "beat"; value: 3 } PauseAnimation { duration: 75 } PropertyAction { target: board; property: "beat"; value: 1 } PauseAnimation { duration: 65 } }
        }
    }

    Rectangle { width: board.n * board.cell + 2 * board.pad; height: width; radius: 26; color: Theme.light ? "#0f8f97" : "#0a4249" }
    Repeater {   // the sea, a little lighter where the line has been
        model: board.puzzle ? board.n * board.n : 0
        Rectangle {
            required property int index
            readonly property bool been: board.trail.indexOf(index) >= 0
            x: board.pad + index % board.n * board.cell + 2; y: board.pad + Math.floor(index / board.n) * board.cell + 2
            width: board.cell - 4; height: width; radius: board.cell * 0.18
            color: Theme.light ? (been ? "#8be3da" : "#37bdb9") : (been ? "#1f8a8c" : "#11656b")
            Rectangle { visible: index === board.over && board.cursor < 0; anchors.fill: parent; radius: parent.radius; color: "#ffffff"; opacity: 0.16 }
        }
    }
    Canvas {   // a few waves, drawn once
        id: waves
        anchors.fill: parent
        readonly property string key: board.n + "x" + board.cell + (board.puzzle ? "on" : "")
        onKeyChanged: requestPaint()
        onPaint: {
            var g = getContext("2d"), c = board.cell
            g.reset(); g.strokeStyle = "rgba(255,255,255,0.2)"; g.lineWidth = Math.max(1.5, c * 0.03); g.lineCap = "round"
            if (!board.puzzle) return
            for (var i = 0; i < board.n * board.n; i++) {
                if ((i * 7 + Math.floor(i / board.n) * 3) % 4) continue
                var x = board.cx(i) - c * (0.3 - (i * 5 % 3) * 0.06), y = board.cy(i) + c * ((i * 11 % 5) * 0.1 - 0.2), w = c * 0.13
                g.beginPath(); g.moveTo(x, y); g.quadraticCurveTo(x + w / 2, y - w * 0.6, x + w, y); g.quadraticCurveTo(x + w * 1.5, y + w * 0.6, x + w * 2, y); g.quadraticCurveTo(x + w * 2.5, y - w * 0.6, x + w * 3, y); g.stroke()
            }
        }
    }
    Repeater {
        model: board.puzzle ? Object.keys(board.puzzle.marks) : []
        PuzzlePic { required property string modelData; size: Math.round(board.cell * 1.02); x: board.cx(Number(modelData)) - size / 2; y: board.cy(Number(modelData)) - size / 2; name: "isle-" + (1 + board.puzzle.marks[modelData] % 3) }
    }
    Repeater {
        model: board.puzzle ? board.n * board.n : 0
        Canvas {
            id: piece
            required property int index
            readonly property string way: board.pieces[index] || ""
            x: board.pad + index % board.n * board.cell; y: board.pad + Math.floor(index / board.n) * board.cell
            width: board.cell; height: board.cell
            visible: way !== ""
            onWayChanged: requestPaint()
            onWidthChanged: requestPaint()
            onPaint: {
                var g = getContext("2d"), c = width, m = c / 2, sides = way.replace(/[o*]/g, ""), lit = way.indexOf("*") >= 0
                g.reset()
                if (way === "") return
                function trace() {   // from one side to the other with a round corner, or from a side to the middle
                    function at(s) { return s === "L" ? [-2, m] : s === "R" ? [c + 2, m] : s === "U" ? [m, -2] : [m, c + 2] }
                    var a = at(sides.charAt(0)), b = sides.length > 1 ? at(sides.charAt(1)) : [m, m]
                    g.beginPath(); g.moveTo(a[0], a[1])
                    if (sides.length > 1 && a[0] !== b[0] && a[1] !== b[1]) g.arcTo(m, m, b[0], b[1], c * 0.34)
                    g.lineTo(b[0], b[1])
                }
                g.lineCap = "round"; g.lineJoin = "round"
                if (sides === "") { g.fillStyle = "#ffffff"; g.beginPath(); g.arc(m, m, c * 0.17, 0, 7); g.fill(); return }
                g.strokeStyle = "rgba(0,40,44,0.28)"; g.lineWidth = c * 0.36; g.translate(0, c * 0.05); trace(); g.stroke(); g.translate(0, -c * 0.05)
                g.strokeStyle = "#ffffff"; g.lineWidth = c * 0.34; trace(); g.stroke()
                var fill = g.createLinearGradient(-x, -y, board.width - x, board.height - y)
                fill.addColorStop(0, "#ffd75e"); fill.addColorStop(1, "#ff9438")
                g.strokeStyle = lit ? "#fffbe0" : fill; g.lineWidth = c * 0.2; trace(); g.stroke()
            }
        }
    }
    Canvas {   // a hint: where to fly next, in dots
        id: dots
        anchors.fill: parent
        readonly property var way: board.game && board.game.hint && board.game.hint.path ? board.game.hint.path : []
        visible: way.length > 0
        onWayChanged: requestPaint()
        onPaint: {
            var g = getContext("2d"); g.reset(); g.fillStyle = "#fff3c4"
            for (var k = 1; k < way.length; k++) for (var q = k === 1 ? 2 : 1; q <= 3; q++) { g.beginPath(); g.arc(board.cx(way[k - 1]) + (board.cx(way[k]) - board.cx(way[k - 1])) * q / 3, board.cy(way[k - 1]) + (board.cy(way[k]) - board.cy(way[k - 1])) * q / 3, board.cell * 0.065, 0, 7); g.fill() }
        }
    }
    Repeater {
        model: board.game && board.game.hint ? board.game.hint.cells : []
        Rectangle {
            required property int modelData
            x: board.cx(modelData) - width / 2; y: board.cy(modelData) - height / 2; width: board.cell - 6; height: width; radius: board.cell * 0.18
            color: "transparent"; border.width: 4; border.color: board.game.hint && board.game.hint.wrong ? "#ff6b78" : "#ffd75e"
        }
    }
    Repeater {
        model: board.puzzle ? Object.keys(board.puzzle.marks) : []
        Rectangle {
            id: stop
            required property string modelData
            readonly property int number: board.puzzle.marks[modelData]
            readonly property bool been: number <= board.reached
            readonly property bool next: number === board.reached + 1
            readonly property bool refused: !!board.game && board.game.refused === Number(modelData)
            width: Math.round(board.cell * 0.42); height: width; radius: width / 2
            x: board.cx(Number(modelData)) - width / 2; y: board.cy(Number(modelData)) - height / 2
            color: been ? "#ffc93c" : "#0e2f33"
            border.width: next ? Math.max(2, board.cell * 0.045) : 0; border.color: "#ffffff"
            Label { anchors.centerIn: parent; text: stop.number; size: parent.width * 0.58; font.weight: Font.Bold; color: stop.been ? "#3a2600" : "#ffffff" }
            SequentialAnimation {
                id: shake
                NumberAnimation { target: stop; property: "scale"; to: 1.28; duration: 80 }
                NumberAnimation { target: stop; property: "scale"; to: 1; duration: 220; easing.type: Easing.OutBack }
            }
            onRefusedChanged: if (refused && !Reward.calm) shake.restart()
            onBeenChanged: if (been && !Reward.calm) shake.restart()
        }
    }
    Repeater {
        model: board.puzzle ? board.puzzle.walls : []
        PuzzlePic {
            required property var modelData
            readonly property bool upright: Math.abs(modelData[0] - modelData[1]) === 1     // between two squares side by side
            size: 1
            width: Math.round(board.cell * (upright ? 0.4 : 1.1)); height: Math.round(board.cell * (upright ? 1.06 : 0.34))
            x: (board.cx(modelData[0]) + board.cx(modelData[1])) / 2 - width / 2; y: (board.cy(modelData[0]) + board.cy(modelData[1])) / 2 - height / 2
            name: upright ? "cloud-v" : "cloud-h"
        }
    }
    PuzzlePic {
        id: bird
        readonly property int head: board.trail.length ? board.trail[board.trail.length - 1] : board.first
        readonly property int before: board.trail.length > 1 ? board.trail[board.trail.length - 2] : head
        readonly property bool resting: !board.trail.length
        property real turn: 0
        visible: !!board.puzzle
        size: Math.round(board.cell * (resting ? 0.72 : 1.02))
        name: "bird-" + board.beat
        x: board.cx(before) + (board.cx(head) - board.cx(before)) * board.t - width / 2 + (resting ? board.cell * 0.27 : 0)
        y: board.cy(before) + (board.cy(head) - board.cy(before)) * board.t - height / 2 - (resting ? board.cell * 0.27 : 0)
        rotation: turn + (before === head ? 40 : head === before + 1 ? 90 : head === before - 1 ? 270 : head > before ? 180 : 0)
    }
}
