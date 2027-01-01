// One puzzle: the board on the left, and beside it the rule, how far it is, what was just said, and the tools.
import QtQuick
import FeatherUI 1.0

FocusScope {
    id: play
    property var game: null
    readonly property bool side: width >= 760
    readonly property real panel: side ? Math.min(360, Math.max(290, width * 0.27)) : width - 40
    readonly property real size: Math.max(180, Math.floor(side ? Math.min(height - 92, width - panel - 84) : Math.min(width - 40, height - 330)))
    readonly property int n: game.puzzle ? game.puzzle.n : 6
    readonly property bool flight: game.open === "flight"
    property int cursor: -1          // the square the arrow keys are on; -1 while the mouse is used
    property int over: -1

    onVisibleChanged: { cursor = -1; over = -1 }
    Connections { target: play.game; function onPuzzleChanged() { play.cursor = -1; play.over = -1 } }

    Keys.onPressed: function (e) {
        var g = play.game, ctrl = e.modifiers & Qt.ControlModifier
        e.accepted = true
        if (e.key === Qt.Key_Escape) { if (g.guide) g.guide = false; else g.leave() }
        else if (g.guide || g.result) e.accepted = false
        else if (ctrl && e.key === Qt.Key_Z) g.undo()
        else if (ctrl) e.accepted = false
        else if (e.key === Qt.Key_Left) move(0, -1)
        else if (e.key === Qt.Key_Right) move(0, 1)
        else if (e.key === Qt.Key_Up) move(-1, 0)
        else if (e.key === Qt.Key_Down) move(1, 0)
        else if (e.key === Qt.Key_H) g.help()
        else if (e.key === Qt.Key_Backspace && flight) g.undo()
        else if (cursor >= 0 && !flight && (e.key === Qt.Key_Space || e.key === Qt.Key_Return || e.key === Qt.Key_Enter)) g.tap(cursor)
        else if (cursor >= 0 && !flight && (e.key === Qt.Key_Backspace || e.key === Qt.Key_Delete || e.key === Qt.Key_0)) g.set(cursor, 0)
        else if (cursor >= 0 && !flight && (e.key === Qt.Key_1 || e.key === Qt.Key_2)) g.set(cursor, e.key === Qt.Key_1 ? 1 : 2)
        else e.accepted = false
    }
    function move(dr, dc) {
        var g = play.game
        if (!g.puzzle || g.won) return
        if (flight) {
            if (!g.trail.length) { for (var i in g.puzzle.marks) if (g.puzzle.marks[i] === 1) g.walk(Number(i), false); return }
            var head = g.trail[g.trail.length - 1], r = Math.floor(head / n) + dr, c = head % n + dc
            if (r >= 0 && c >= 0 && r < n && c < n) g.walk(r * n + c, false)
            return
        }
        var at = cursor < 0 ? 0 : cursor
        if (cursor >= 0) at = Math.max(0, Math.min(n - 1, Math.floor(at / n) + dr)) * n + Math.max(0, Math.min(n - 1, at % n + dc))
        cursor = at
    }

    // ---------- the top ----------
    Row {
        id: top
        x: 20; y: 14; spacing: 12
        IconBtn { icon: "back"; name: "All puzzles"; filled: true; onClicked: play.game.leave() }
        Rectangle { width: 40; height: 40; radius: 20; color: "#ffffff"; PuzzlePic { anchors.centerIn: parent; size: 38; name: "logo-" + play.game.kind.id } }
        Label { anchors.verticalCenter: parent.verticalCenter; text: play.game.kind.title; size: 21; font.weight: Font.Bold }
    }
    Row {
        anchors.right: parent.right; anchors.rightMargin: 20; y: 15; spacing: 10
        Rectangle {
            width: 96; height: 38; radius: 19; color: Theme.s2
            Label { anchors.centerIn: parent; text: play.game.clock(play.game.seconds); size: 16; font.weight: Font.Bold }
        }
        Rectangle {
            width: left.width + 30; height: 38; radius: 19; color: Theme.s2
            Row {
                id: left
                anchors.centerIn: parent; spacing: 8
                Gl { anchors.verticalCenter: parent.verticalCenter; size: 17; name: "clock"; color: play.game.allowed && play.game.host.gameLeft < 180 ? Reward.quest.bar : Reward.token.bar }
                Label { anchors.verticalCenter: parent.verticalCenter; size: 13; font.weight: Font.DemiBold; text: play.game.allowed ? Math.ceil(play.game.host.gameLeft / 60) + " min left" : "Time is up" }
            }
        }
    }

    // ---------- the board ----------
    Item {
        id: table
        x: play.side ? Math.round((play.width - play.size - 28 - play.panel) / 2) : Math.round((play.width - play.size) / 2)
        y: play.side ? 66 + Math.round((play.height - 82 - play.size) / 2) : 66
        width: play.size; height: play.size
        opacity: play.game.open !== "" && !play.game.allowed && !play.game.won ? 0.25 : 1
        Loader {
            id: board
            anchors.fill: parent
            active: !!play.game.puzzle
            source: active ? {nests: "PuzzleNests.qml", daynight: "PuzzleSky.qml", flight: "PuzzleFlight.qml"}[play.game.open] || "" : ""
            onLoaded: item.game = play.game
            readonly property real cell: item ? item.cell : 1
            // the board settles into place once when it opens
            NumberAnimation on scale { id: settle; running: false; from: 0.965; to: 1; duration: 200; easing.type: Easing.OutCubic }
            onItemChanged: if (item && !Reward.calm) settle.restart()
        }
        Binding { target: board.item; property: "over"; value: play.game.playing ? play.over : -1; when: !!board.item }
        Binding { target: board.item; property: "cursor"; value: play.game.playing ? play.cursor : -1; when: !!board.item }
        MouseArea {
            id: hand
            anchors.fill: parent
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            cursorShape: play.game.playing && play.over >= 0 ? Qt.PointingHandCursor : Qt.ArrowCursor
            property int last: -1
            property bool sweeping: false
            function at(e) {
                if (!board.item) return -1
                var c = Math.floor((e.x - board.item.pad) / board.cell), r = Math.floor((e.y - board.item.pad) / board.cell)
                return c < 0 || r < 0 || c >= play.n || r >= play.n ? -1 : r * play.n + c
            }
            onPressed: function (e) {
                play.forceActiveFocus()
                play.cursor = -1
                last = at(e)
                var g = play.game
                sweeping = g.open === "nests" && e.button === Qt.LeftButton && last >= 0 && g.cells[last] === 0
                if (e.button === Qt.RightButton && !play.flight) { if (last >= 0) g.set(last, g.cells[last] === 2 ? 0 : 2) }
                else g.tap(last)
                g.stroke = sweeping
            }
            onPositionChanged: function (e) {
                var i = at(e)
                play.over = i
                if (!pressed || i < 0 || i === last) return
                // a fast stroke can jump over squares: fill in the ones between
                var n = play.n, r = Math.floor(last / n), c = last % n, r2 = Math.floor(i / n), c2 = i % n
                if (last < 0) { r = r2; c = c2 }
                do {
                    if (c !== c2 && (Math.abs(c2 - c) >= Math.abs(r2 - r) || r === r2)) c += c2 > c ? 1 : -1
                    else if (r !== r2) r += r2 > r ? 1 : -1
                    if (play.flight) play.game.walk(r * n + c, false)
                    else if (sweeping) play.game.sweep(r * n + c)
                } while (r !== r2 || c !== c2)
                last = i
            }
            onReleased: play.game.stroke = false
            onExited: play.over = -1
        }
    }
    // out of game time: the board waits
    Rectangle {
        visible: play.game.open !== "" && !play.game.allowed && !play.game.won
        anchors.centerIn: table
        width: Math.min(340, table.width - 24); height: wait.height + 44; radius: 26; color: Theme.s3
        Column {
            id: wait
            anchors.centerIn: parent; width: parent.width - 44; spacing: 10
            Gl { anchors.horizontalCenter: parent.horizontalCenter; size: 34; name: "clock"; color: Reward.token.bar }
            Label { width: parent.width; horizontalAlignment: Text.AlignHCenter; text: (play.game.host && play.game.host.gameOver) || "Game time is used up"; size: 18; font.weight: Font.Bold }
            Muted { width: parent.width; horizontalAlignment: Text.AlignHCenter; text: "Your board is kept until the end of the day. Come back when you have more time."; size: 13.5 }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter; spacing: 10
                Cta { ghost: true; label: "All puzzles"; onClicked: play.game.leave() }
                Cta { visible: typeof sh !== "undefined" && Theme.allowed("rewards") && !(play.game.host && play.game.host.gameOver); label: "Use a game pass"; onClicked: sh.open("rewards") }
            }
        }
    }

    // ---------- beside it ----------
    component Tool: Tap {
        id: tool
        property string icon
        property string pic: ""
        property string label
        property string count: ""
        height: 48; ringRadius: 17
        opacity: enabled ? 1 : 0.45
        Accessible.role: Accessible.Button; Accessible.name: label
        Rectangle { anchors.fill: parent; radius: tool.pressed ? 12 : 17; color: tool.hovered && tool.enabled ? Theme.sel : Theme.s3; Behavior on radius { NumberAnimation { duration: 120 } } }
        Row {
            anchors.centerIn: parent; spacing: 8
            Gl { visible: !tool.pic; anchors.verticalCenter: parent.verticalCenter; size: 18; name: tool.icon || "undo" }
            PuzzlePic { visible: !!tool.pic; anchors.verticalCenter: parent.verticalCenter; size: 22; name: tool.pic }
            Label { anchors.verticalCenter: parent.verticalCenter; text: tool.label; size: 14; font.weight: Font.DemiBold }
            Rectangle {
                visible: !!tool.count; anchors.verticalCenter: parent.verticalCenter; width: 22; height: 22; radius: 11; color: Reward.coin.tint
                Label { anchors.centerIn: parent; text: tool.count; size: 12; font.weight: Font.Bold; color: Reward.coin.onTint }
            }
        }
    }
    Column {
        id: beside
        visible: !!play.game.puzzle
        x: play.side ? table.x + table.width + 28 : 20
        y: play.side ? table.y : table.y + table.height + 16
        width: play.panel
        spacing: 12
        Rectangle {
            width: parent.width; height: rules.height + 36; radius: 24; color: Theme.s2
            Column {
                id: rules
                x: 20; y: 18; width: parent.width - 40; spacing: 14
                Label { width: parent.width; wrapMode: Text.Wrap; lineHeight: 1.2; text: play.game.kind.rule; size: 15 }
                Item {
                    width: parent.width; height: 32
                    Label { text: play.game.won ? "Finished" : play.game.filled + " of " + play.game.whole + " " + play.game.kind.unit; size: 13; font.weight: Font.DemiBold; color: play.game.won ? Reward.done.bar : Theme.text2 }
                    Bar { y: 24; width: parent.width; implicitHeight: 8; radius: 4; slide: Reward.calm ? 0 : 160; fill: play.game.won ? Reward.done.bar : Reward.xp.bar; value: play.game.filled / play.game.whole }
                }
            }
        }
        Grid {
            visible: !play.game.won
            columns: 2; spacing: 10
            readonly property real w: (width - 10) / 2
            width: parent.width
            Tool { width: parent.w; icon: "undo"; label: "Undo"; enabled: play.game.playing && play.game.past.length > 0; onClicked: { play.game.undo(); play.forceActiveFocus() } }
            Tool { width: parent.w; icon: "restart"; label: "Clear"; enabled: play.game.playing && (play.flight ? play.game.filled > 0 : true); onClicked: { play.game.clear(); play.forceActiveFocus() } }
            Tool { width: parent.w; pic: "lamp"; label: "Hint"; count: "" + play.game.hintsLeft; enabled: play.game.playing && play.game.hintsLeft > 0; onClicked: { play.game.help(); play.forceActiveFocus() } }
            Tool { width: parent.w; icon: "info"; label: "How to play"; enabled: play.game.allowed; onClicked: play.game.guide = true }
        }
        Row {   // a finished board, opened again
            visible: play.game.won && !play.game.result
            spacing: 10
            Cta { ghost: true; label: "Play it again"; enabled: play.game.allowed; onClicked: play.game.start(play.game.open, true) }
            Cta { label: "All puzzles"; onClicked: play.game.leave() }
        }
        // what was just said: a hint with its reason, or why a move was refused
        Rectangle {
            id: said
            readonly property bool tip: !!play.game.hint
            readonly property string words: play.game.won ? "" : tip ? play.game.hint.text : play.game.say
            visible: words !== ""
            width: parent.width; height: Math.max(56, line.height + 32); radius: 24
            color: tip && !play.game.hint.wrong ? Reward.coin.tint : Reward.quest.tint
            onWordsChanged: if (words && !Reward.calm) arrive.restart()
            NumberAnimation { id: arrive; target: said; property: "opacity"; from: 0.2; to: 1; duration: 180 }
            PuzzlePic { visible: said.tip; x: 16; y: 15; size: 26; name: "lamp" }
            Label {
                id: line
                x: said.tip ? 54 : 20; y: 16; width: parent.width - x - 18; wrapMode: Text.Wrap; lineHeight: 1.18
                text: said.words; size: 14; color: said.tip && !play.game.hint.wrong ? Reward.coin.onTint : Reward.quest.onTint
            }
        }
    }

    Loader {
        anchors.fill: parent
        active: play.game.guide && play.game.open !== ""
        source: "PuzzlesGuide.qml"
        onLoaded: { item.game = play.game; item.forceActiveFocus() }
        onActiveChanged: if (!active) play.forceActiveFocus()
    }
    // the board's own small celebration comes first
    Timer { id: later; interval: Reward.calm ? 250 : 1250; onTriggered: play.shown = true }
    property bool shown: false
    readonly property bool ended: !!play.game.result
    onEndedChanged: { shown = false; if (ended) later.restart(); else later.stop() }
    Loader {
        anchors.fill: parent
        active: play.shown && play.ended
        source: "PuzzlesEnd.qml"
        onLoaded: { item.game = play.game; item.forceActiveFocus(); item.go() }
    }
}
