// Puzzles: three a day, made on this computer. The desktop hands in `host`: the date, the game time left, what
// is solved today, best times, half done boards, and ways to report a solved one and to keep a board.
// This file holds the game; what it looks like is in PuzzlesList, PuzzlesPlay (with one board for each kind),
// PuzzlesGuide and PuzzlesEnd.
import QtQuick
import FeatherUI 1.0
import "logic.js" as L

Item {
    id: page
    property var host: null
    readonly property var kinds: [
        {id: "nests", title: "Nests", rule: "One egg in every row, every column and every colour. Eggs never touch, not even at a corner.", short: "One egg in every row and colour.", unit: "eggs", usual: 240},
        {id: "daynight", title: "Day & Night", rule: "Three suns and three moons in every row and column. Never three alike side by side.", short: "Never three suns or moons in a row.", unit: "squares", usual: 240},
        {id: "flight", title: "Flight Path", rule: "Draw one line through every square, from 1 to 8 in order. It can't pass a cloud.", short: "One line through every square.", unit: "squares", usual: 150}]
    readonly property var kind: kinds.filter(function (k) { return k.id === page.open })[0] || kinds[0]
    readonly property bool allowed: !!host && host.gameLeft > 0
    readonly property string day: host ? host.day : ""
    readonly property var solved: host && host.solved ? host.solved : ({})
    readonly property var log: host && host.log ? host.log : ({})      // best time, days in a row; empty on an older Feather
    readonly property int solvedToday: kinds.filter(function (k) { return page.solved[k.id] !== undefined }).length

    property string open: ""          // "", "nests", "daynight" or "flight"
    property string openDay: ""       // the day this board belongs to
    property var puzzle: null
    property var cells: []            // nests: 0 empty, 1 ruled out, 2 egg. day and night: 0 empty, 1 sun, 2 moon
    property var trail: []            // flight path: the squares flown through
    property var past: []             // boards before each move, for undo
    property var bad: ({})
    property var hint: null
    property int hints: 0             // used on this board; three for each puzzle
    readonly property int hintsLeft: 3 - hints
    property int seconds: 0
    property bool won: false
    property var result: null         // what the end screen shows
    property string say: ""           // one line under the rules: what was just refused, and why
    property int refused: -1          // the square that was refused, for a small shake
    property bool guide: false
    property int stamp: 0             // goes up when a board was kept, so the list looks again
    property bool again: false        // a second go at a solved puzzle: for fun, it doesn't count
    readonly property bool playing: open !== "" && !!puzzle && !won && allowed && !guide
    readonly property int filled: open === "nests" ? cells.filter(function (v) { return v === 2 }).length
        : open === "daynight" ? cells.filter(function (v) { return v > 0 }).length : trail.length
    readonly property int whole: !puzzle ? 1 : open === "nests" ? puzzle.n : puzzle.n * puzzle.n

    function clock(s) { return Math.floor(s / 60) + ":" + ("0" + Math.floor(s % 60)).slice(-2) }
    function runOf(id) { return log[id] ? log[id].run || 0 : 0 }
    function bestOf(id) { return log[id] ? log[id].best || 0 : 0 }
    function keptOf(id) { return solved[id] === undefined ? L.held(day, id, host && host.boards ? host.boards[id] : "") : "" }

    function openArg(id) { if (kinds.some(function (k) { return k.id === id })) start(id) }   // from the Games app
    function start(id, fresh) {
        if (!allowed && solved[id] === undefined) return
        leave()
        open = id
        openDay = day
        past = []; bad = {}; hint = null; hints = 0; seconds = 0; say = ""; refused = -1; won = false; result = null; guide = false
        again = !!fresh
        puzzle = null
        making.restart()              // one frame later, so the screen changes at once even on a slow computer
    }
    function ready() {
        var p = L.today(open, openDay)
        if (!p) return
        var board = null
        if (solved[open] !== undefined && !again) {     // look at a finished one
            cells = open === "nests" ? p.region.map(function (x, i) { return p.answer.indexOf(i) >= 0 ? 2 : 0 }) : open === "daynight" ? p.answer.slice() : []
            trail = open === "flight" ? p.answer.slice() : []
            seconds = solved[open]
            won = true
        } else {
            board = again ? null : L.unpacked(open, p, keptOf(open))
            cells = board ? board.cells : blank(p)
            trail = board ? board.trail : []
            seconds = board ? board.seconds : 0
            hints = board ? board.hints : 0
        }
        puzzle = p
        bad = problems()
        if (!won && !board && !again && !(log[open] && log[open].count) && !L.seen[open]) guide = true   // the very first time
        L.seen[open] = true
        table.forceActiveFocus()
    }
    function blank(p) { return open === "daynight" ? p.given.slice() : open === "nests" ? p.region.map(function () { return 0 }) : [] }
    function leave() {
        if (open !== "" && !won) keep()
        open = ""
        puzzle = null
    }
    // ---------- a board that waits ----------
    function keep() {
        if (!puzzle || won || again || openDay !== day) return
        var text = filled > (open === "daynight" ? puzzle.given.filter(function (v) { return v }).length : 0) || cells.indexOf(1) >= 0 || hints ? L.packed(open, open === "flight" ? trail : cells, seconds, hints) : ""
        L.hold(day, open, text)
        stamp++
        if (host && host.keep) host.keep(open, text)
    }
    Timer { id: keeping; interval: 1500; onTriggered: page.keep() }
    Timer { id: making; interval: 30; onTriggered: page.ready() }
    Component.onDestruction: keep()
    onAllowedChanged: if (!allowed) keep()
    onDayChanged: if (open !== "" && openDay !== "" && openDay !== day && !result) { open = ""; puzzle = null }   // midnight: a new set
    Timer { interval: 1000; repeat: true; running: page.playing && page.visible && page.Window.active; onTriggered: page.seconds++ }

    // ---------- moves ----------
    function remember() { past = past.slice(-199).concat([{cells: cells, trail: trail}]) }
    function problems() { return !puzzle ? {} : open === "nests" ? L.nestsProblems(puzzle, cells) : open === "daynight" ? L.daynightProblems(puzzle, cells) : {} }
    function changed() {
        hint = null; say = ""
        // a fresh problem shows after a moment, so clicking past a sun to a moon doesn't flash; a solved one goes at once
        var now = problems(), left = {}
        for (var i in bad) if (now[i]) left[i] = true
        bad = left
        judging.restart()
        keeping.restart()
        var fin = open === "nests" ? L.nestsSolved(puzzle, cells) : open === "daynight" ? L.daynightSolved(puzzle, cells) : L.flightSolved(puzzle, trail)
        if (fin) finish()
    }
    Timer { id: judging; interval: 450; onTriggered: page.bad = page.problems() }
    function refuse(i, text) { refused = -1; refused = i; say = text }
    function set(i, v) {
        if (!playing || i < 0 || cells[i] === v) return
        if (open === "daynight" && puzzle.given[i]) { refuse(i, "This one was there from the start, so it stays."); return }
        remember()
        var next = cells.slice()
        next[i] = v
        cells = next
        changed()
    }
    function tap(i) { if (open === "flight") walk(i, true); else if (playing && i >= 0) set(i, (cells[i] + 1) % 3) }
    // ruling out several squares in one stroke counts as one move
    property bool stroke: false
    function sweep(i) {
        if (!playing || open !== "nests" || i < 0 || cells[i]) return
        if (!stroke) remember()
        stroke = true
        var next = cells.slice()
        next[i] = 1
        cells = next
        changed()
    }
    // going to a square already on the line takes the line back to it
    function walk(i, tapped) {
        if (!playing || i < 0) return
        var at = trail.indexOf(i), head = trail.length ? trail[trail.length - 1] : -1
        if (at >= 0) {
            if (at === trail.length - 1 || (!tapped && at !== trail.length - 2)) return
            remember()
            trail = trail.slice(0, at + 1)
        } else {
            if (!L.flightCanGo(puzzle, trail, i)) {
                var mark = puzzle.marks[i], next = trail.filter(function (x) { return page.puzzle.marks[x] }).length + 1, near = head >= 0 && L.around(head, puzzle.n).indexOf(i) >= 0
                if (!trail.length) refuse(i, "Start at number 1.")
                else if (near && L.walled(puzzle, head, i)) refuse(i, "A cloud is in the way.")
                else if (near && mark) refuse(i, "Number " + next + " comes before " + mark + ".")
                else if (tapped) refuse(i, "The line goes on to a square beside the bird.")
                return
            }
            remember()
            trail = trail.concat([i])
        }
        changed()
    }
    function undo() {
        if (!playing || !past.length) return
        var was = past[past.length - 1]
        past = past.slice(0, -1)
        cells = was.cells; trail = was.trail
        changed()
    }
    function clear() {
        if (!playing || (open === "flight" ? !trail.length : JSON.stringify(cells) === JSON.stringify(blank(puzzle)))) return
        remember()
        cells = blank(puzzle); trail = []
        changed()
    }
    function help() {
        if (!playing || (hintsLeft < 1 && !hint)) return
        if (hint) return
        var h = L[open + "Hint"](puzzle, open === "flight" ? trail : cells)
        if (!h) return
        hints++
        say = ""
        hint = h
        keep()
    }
    // ---------- the end ----------
    Timer { id: silent; property var show: null; interval: 4000; onTriggered: if (show) show() }   // the service didn't answer
    function finish() {
        won = true
        keeping.stop()
        L.hold(day, open, "")
        var took = Math.max(3, seconds), before = bestOf(open), first = solved[open] === undefined, id = open, alone = hints === 0
        var all = first && solvedToday === kinds.length - 1
        function show(got) {
            page.result = {id: id, seconds: took, xp: got ? got.gained || 0 : first ? -1 : 0, hints: page.hints, counted: first,
                           best: first && alone && before > 0 && took < before, run: got && got.run ? got.run : 0, all: all,
                           coins: got ? got.coins || null : first && !page.host.reports ? {b: 3} : null}
            silent.stop()
        }
        function answer(got) { if (!page.result && page.open === id) show(got) }
        silent.show = function () { answer(null) }
        if (first && host && host.reports) { silent.restart(); host.done(id, took, hints, answer) }
        else { if (first && host) host.done(id, took); show(null) }
    }
    function nextOpen() { var left = kinds.filter(function (k) { return page.solved[k.id] === undefined && k.id !== page.open }); return left.length ? left[0].id : "" }

    PuzzlesList { anchors.fill: parent; visible: page.open === ""; game: page }
    PuzzlesPlay { id: table; anchors.fill: parent; visible: page.open !== ""; game: page }
}
