// Puzzles: three a day, made on this computer. The desktop hands in `host`: the theme's colours, the date,
// the game time left, what is already solved today, and done() to report a solved one.
import QtQuick
import "logic.js" as L

Item {
    id: page
    property var host: null
    property string open: ""          // "", "nests", "daynight" or "flight"
    property var puzzle: null
    property var cells: []
    property var trail: []
    property var bad: ({})
    property bool won: false
    property int seconds: 0
    readonly property var kinds: [
        {id: "nests", title: "Nests", note: "One egg in every row, column and colour. No two eggs touch.", tint: "#e8a33d"},
        {id: "daynight", title: "Day & Night", note: "Fill in suns and moons. Never three alike in a row.", tint: "#5b8def"},
        {id: "flight", title: "Flight Path", note: "Draw one path through every square, in number order.", tint: "#3fb68b"}]
    readonly property var patchColours: ["#f2b8c6", "#f7d488", "#b9e3a8", "#a8d8ef", "#cbb8f0", "#f5c2a0", "#b8e6dc"]
    readonly property color ink: host ? host.text : "#e6e6e6"
    readonly property color dim: host ? host.muted : "#999999"
    readonly property color card: host ? host.surface : "#222222"
    readonly property color card2: host ? host.surface2 : "#2c2c2c"
    readonly property color accent: host ? host.accent : "#4be3a0"
    readonly property bool allowed: !!host && host.gameLeft > 0

    function start(id) {
        if (!allowed) return
        open = id
        won = false
        seconds = 0
        bad = {}
        trail = []
        puzzle = L[id](host.day)
        cells = id === "daynight" ? puzzle.given.slice() : id === "nests" ? Array.from({length: puzzle.n * puzzle.n}, function () { return 0 }) : []
    }
    function finish() {
        won = true
        host.done(open, Math.max(3, seconds))
    }
    function tap(i) {
        if (won || !allowed) return
        var next = cells.slice()
        if (open === "nests") {
            next[i] = (next[i] + 1) % 3
            cells = next
            bad = L.nestsProblems(puzzle, next)
            if (L.nestsSolved(puzzle, next)) finish()
        } else if (open === "daynight") {
            if (puzzle.given[i]) return
            next[i] = (next[i] + 1) % 3
            cells = next
            bad = L.daynightProblems(puzzle, next)
            if (L.daynightSolved(puzzle, next)) finish()
        } else
            walk(i, true)
    }
    // tapping a square already on the path goes back to it; dragging does both too
    function walk(i, tapped) {
        if (won || !allowed) return
        var at = trail.indexOf(i)
        if (at >= 0) {
            if (tapped || at === trail.length - 2) trail = trail.slice(0, at + 1)
            return
        }
        if (!L.flightCanGo(puzzle, trail, i)) return
        trail = trail.concat([i])
        if (L.flightSolved(puzzle, trail)) finish()
    }

    Timer { interval: 1000; repeat: true; running: page.open !== "" && !page.won && page.visible; onTriggered: page.seconds++ }

    // ---------- choosing ----------
    Column {
        visible: page.open === ""
        anchors.horizontalCenter: parent.horizontalCenter
        y: 24
        width: Math.min(680, parent.width - 32)
        spacing: 12
        Text { text: "Today's puzzles"; color: page.ink; font.pixelSize: 24; font.weight: Font.DemiBold }
        Text {
            width: parent.width; wrapMode: Text.Wrap; color: page.dim; font.pixelSize: 14
            text: page.allowed ? "A new set every day. Playing uses game time: " + Math.ceil(page.host.gameLeft / 60) + " min left."
                               : "No game time left. You can get more in Rewards."
        }
        Repeater {
            model: page.kinds
            Rectangle {
                width: parent.width
                height: 84
                radius: 20
                color: page.card
                opacity: page.allowed ? 1 : 0.55
                Rectangle { x: 16; anchors.verticalCenter: parent.verticalCenter; width: 52; height: 52; radius: 16; color: modelData.tint
                    Text { anchors.centerIn: parent; text: modelData.title.charAt(0); color: "#ffffff"; font.pixelSize: 24; font.weight: Font.Bold } }
                Column {
                    x: 82; anchors.verticalCenter: parent.verticalCenter; width: parent.width - x - 120; spacing: 4
                    Text { text: modelData.title; color: page.ink; font.pixelSize: 17; font.weight: Font.DemiBold }
                    Text { width: parent.width; text: modelData.note; color: page.dim; font.pixelSize: 13; wrapMode: Text.Wrap }
                }
                Text {
                    anchors.right: parent.right; anchors.rightMargin: 18; anchors.verticalCenter: parent.verticalCenter
                    readonly property var took: page.host && page.host.solved ? page.host.solved[modelData.id] : undefined
                    text: took !== undefined ? "Solved, " + Math.floor(took / 60) + ":" + ("0" + took % 60).slice(-2) : "Play"
                    color: took !== undefined ? page.dim : page.accent
                    font.pixelSize: 14; font.weight: Font.DemiBold
                }
                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: page.start(modelData.id) }
            }
        }
    }

    // ---------- one puzzle ----------
    Item {
        id: play
        visible: page.open !== ""
        anchors.fill: parent
        readonly property var kind: page.kinds.filter(function (k) { return k.id === page.open })[0] || page.kinds[0]
        Rectangle {
            x: 16; y: 14; width: 40; height: 40; radius: 14; color: page.card2
            Accessible.role: Accessible.Button; Accessible.name: "Back to today's puzzles"
            Image { anchors.centerIn: parent; width: 20; height: 20; sourceSize: Qt.size(20, 20); source: "image://art/gl/back/" + ("" + page.ink).slice(-6) }
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: page.open = "" }
        }
        Text { x: 68; y: 21; text: play.kind.title; color: page.ink; font.pixelSize: 19; font.weight: Font.DemiBold }
        Text { anchors.right: parent.right; anchors.rightMargin: 18; y: 23; color: page.dim; font.pixelSize: 15
            text: Math.floor(page.seconds / 60) + ":" + ("0" + page.seconds % 60).slice(-2) }
        Text {
            id: rule
            anchors.horizontalCenter: parent.horizontalCenter; y: 60; width: parent.width - 40; horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap; color: page.won ? page.accent : page.dim; font.pixelSize: 14
            text: page.won ? "Solved. Your reward is in the chest." : !page.allowed ? "Game time is used up. Your board waits for next time." : play.kind.note
        }
        Grid {
            id: board
            readonly property int n: page.puzzle ? page.puzzle.n : 6
            readonly property real side: Math.floor(Math.min(64, (play.height - 128) / n - 3, (play.width - 40) / n - 3))
            anchors.horizontalCenter: parent.horizontalCenter
            y: rule.y + rule.height + 14
            columns: n
            spacing: 3
            Repeater {
                model: page.puzzle ? page.puzzle.n * page.puzzle.n : 0
                Rectangle {
                    width: board.side
                    height: board.side
                    radius: 10
                    readonly property int value: page.cells[index] || 0
                    readonly property int step: page.trail.indexOf(index)
                    color: page.open === "nests" ? page.patchColours[page.puzzle.region[index] || 0] : page.open === "flight" && step >= 0 ? play.kind.tint : page.card2
                    border.width: page.bad[index] ? 3 : 0
                    border.color: "#e5484d"
                    // nests: a cross to rule a square out, or an egg
                    Text { visible: page.open === "nests" && value === 1; anchors.centerIn: parent; text: "×"; color: "#5b5148"; font.pixelSize: parent.width * 0.5 }
                    Rectangle { visible: page.open === "nests" && value === 2; anchors.centerIn: parent; width: parent.width * 0.46; height: parent.height * 0.6
                        radius: width / 2; color: "#fffdf6"; border.width: 2; border.color: "#6d5a46" }
                    // day and night
                    Rectangle { visible: page.open === "daynight" && value === 1; anchors.centerIn: parent; width: parent.width * 0.5; height: width; radius: width / 2; color: "#f2a93b" }
                    Item {
                        visible: page.open === "daynight" && value === 2; anchors.centerIn: parent; width: parent.width * 0.5; height: width
                        Rectangle { anchors.fill: parent; radius: width / 2; color: "#6f9bf5" }
                        Rectangle { x: parent.width * 0.34; y: -parent.height * 0.08; width: parent.width * 0.8; height: width; radius: width / 2; color: page.card2 }
                    }
                    Rectangle { visible: page.open === "daynight" && !!page.puzzle.given && page.puzzle.given[index] > 0; x: 5; y: 5; width: 5; height: 5; radius: 3; color: page.dim }
                    // flight path: the numbers, and how far the line has come
                    Rectangle {
                        visible: page.open === "flight" && !!page.puzzle.marks && page.puzzle.marks[index] !== undefined
                        anchors.centerIn: parent; width: parent.width * 0.6; height: width; radius: width / 2; color: "#1d2b25"
                        Text { anchors.centerIn: parent; text: parent.visible ? page.puzzle.marks[index] : ""; color: "#ffffff"; font.pixelSize: parent.width * 0.5; font.weight: Font.Bold }
                    }
                    Text { visible: page.open === "flight" && step >= 0 && !(page.puzzle.marks && page.puzzle.marks[index] !== undefined); anchors.centerIn: parent
                        text: step + 1; color: "#0c2a1f"; font.pixelSize: parent.width * 0.26 }
                }
            }
        }
        MouseArea {
            x: board.x; y: board.y; width: board.width; height: board.height
            property int last: -1
            function at(px, py) {
                var step = board.side + 3, c = Math.floor(px / step), r = Math.floor(py / step)
                return c < 0 || r < 0 || c >= board.n || r >= board.n ? -1 : r * board.n + c
            }
            onPressed: function (e) { last = at(e.x, e.y); if (last >= 0) page.tap(last) }
            onPositionChanged: function (e) {
                var i = at(e.x, e.y)
                if (page.open === "flight" && i >= 0 && i !== last) { last = i; page.walk(i, false) }
            }
        }
        // the signs between neighbours in Day & Night
        Repeater {
            model: page.open === "daynight" && page.puzzle && page.puzzle.links ? page.puzzle.links : []
            Rectangle {
                readonly property real step: board.side + 3
                readonly property real cx: ((modelData[0] % board.n) + (modelData[1] % board.n)) / 2 * step + board.side / 2
                readonly property real cy: (Math.floor(modelData[0] / board.n) + Math.floor(modelData[1] / board.n)) / 2 * step + board.side / 2
                x: board.x + cx - width / 2; y: board.y + cy - height / 2
                width: 17; height: 17; radius: 9; color: page.card
                Text { anchors.centerIn: parent; text: modelData[2] ? "=" : "×"; color: page.ink; font.pixelSize: 13; font.weight: Font.Bold }
            }
        }
    }
}
