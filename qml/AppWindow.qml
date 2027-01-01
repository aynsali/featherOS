// One Feather window: its own title bar with minimise, maximise and close at the top right.
import QtQuick
import "."

Item {
    id: win
    property string app
    property string pending
    property bool maxed: false
    function openArg(a) { if (page.item && page.item.openArg) page.item.openArg(a); else pending = a }
    function setMaxed(on) { maxed = on }
    // empty, not a wrong file name, for the moment before the package's details have arrived
    function own(a) {
        var names = {arena: "Arena", rewards: "Rewards", quran: "Quran", code: "Code", notes: "Notes", parent: "ParentPage", settings: "Settings", screentime: "ScreenTime", games: "Games", files: "Files", audio: "Audio"}
        return names[a] ? names[a] + ".qml" : ""
    }
    // apps drawn in the new design fill the window themselves, out to their own panel
    readonly property bool framed: !!pack.type || ["academic", "ilm", "build", "settings", "files", "notes", "audio"].indexOf(app) >= 0
    readonly property bool study: ["academic", "ilm", "build"].indexOf(app) >= 0
    readonly property bool active: Window.active
    readonly property int corner: maxed ? 0 : 16

    Rectangle { anchors.fill: parent; radius: win.corner; color: Theme.s1; antialiasing: true }

    Item {
        id: bar
        width: parent.width
        height: 44
        MouseArea {
            anchors.fill: parent
            property point down
            property bool moved: false
            onPressed: function (m) { down = Qt.point(m.x, m.y); moved = false }
            onPositionChanged: function (m) { if (!moved && pressed && Math.abs(m.x - down.x) + Math.abs(m.y - down.y) > 5) { moved = true; sh.winDrag(win.app) } }
            onDoubleClicked: sh.winMax(win.app)
        }
        Row {
            x: 14; anchors.verticalCenter: parent.verticalCenter
            spacing: 10
            opacity: win.active ? 1 : 0.6
            Art { anchors.verticalCenter: parent.verticalCenter; size: 22; source: Theme.img("app", win.app || "files") }
            Label { anchors.verticalCenter: parent.verticalCenter; text: (Theme.apps[win.app] || ["", ""])[0]; size: 14; font.weight: Font.Medium }
        }
        Row {
            anchors.right: parent.right; anchors.rightMargin: 8; anchors.verticalCenter: parent.verticalCenter
            spacing: 4
            Repeater {
                model: ["min", "max", "close"]
                Tap {
                    width: 32; height: 32
                    opacity: win.active ? 1 : 0.6
                    onClicked: modelData === "close" ? sh.winClose(win.app) : modelData === "min" ? sh.winMin(win.app) : sh.winMax(win.app)
                    Rectangle { anchors.fill: parent; radius: 16; color: parent.hovered ? (modelData === "close" ? "#c5352b" : Theme.s3) : "transparent" }
                    Gl { anchors.centerIn: parent; size: 17; name: modelData === "max" && win.maxed ? "restore" : modelData; color: parent.hovered && modelData === "close" ? "#ffffff" : Theme.text }
                }
            }
        }
    }

    readonly property var pack: app ? sh.package(app) : ({})
    readonly property bool lesson: pack.type === "learning" || study   // shown by the learning screens package
    // what a game package is given: the theme, the day, game time, and a way to say a puzzle is solved
    QtObject {
        id: host
        readonly property color text: Theme.text
        readonly property color muted: Theme.text2
        readonly property color surface: Theme.s1
        readonly property color surface2: Theme.s2
        readonly property color accent: Theme.accent
        readonly property real gameLeft: S.game_left || 0
        // why no pass would help now: one of the parent's maximums for games is reached
        readonly property string gameOver: !S.maxima || S.maxima.game_room >= 1 ? ""
            : S.maxima.game_week_binds ? "This week's game time is used up" : "That is the most game time for today"
        readonly property string day: S.day || ""
        readonly property var solved: S.puzzles || ({})
        readonly property var log: S.puzzle_log || ({})          // best time, days in a row, days solved
        readonly property var boards: S.puzzle_boards || ({})    // half done ones, kept until the end of the day
        readonly property bool reports: true                     // done() answers what was earned
        function done(puzzle, seconds, hints, then) { Theme.act("puzzle_solved", {puzzle: puzzle, seconds: seconds, hints: hints || 0}, then, then ? function () { then(null) } : undefined) }
        function keep(puzzle, board) { sh.call("puzzle_keep", {puzzle: puzzle, board: board}, function () {}) }
        // the app API, version 1 (docs/api.md)
        readonly property int api: 1
        readonly property string app: win.app
        function finished(item) { Theme.act("app_done", {app: win.app, item: item}) }
    }
    Enter { item: body; rise: 8; time: 200 }
    Item {
        id: body
        y: 44
        width: parent.width
        height: parent.height - y
        Loader {
            id: page
            anchors.fill: parent
            anchors.margins: win.framed ? 0 : 16
            focus: true
            source: !win.app ? "" : win.lesson ? (sh.package("learn").qml || "LangApp.qml") : win.pack.qml ? win.pack.qml : win.own(win.app)
            onLoaded: {
                if (win.lesson) item.kind = win.app
                else if (win.pack.qml) item.host = host
                if (win.pending && item.openArg) item.openArg(win.pending)
                win.pending = ""
            }
            onStatusChanged: if (status === Loader.Error) sh.screenFailed(win.app)
        }
        // never an empty window: say that it failed, and let them try again
        Column {
            visible: page.status === Loader.Error
            anchors.centerIn: parent
            width: Math.min(420, parent.width - 48)
            spacing: 10
            Art { anchors.horizontalCenter: parent.horizontalCenter; size: 56; source: Theme.img("app", win.app || "files") }
            Label { width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap; size: 18; font.weight: Font.DemiBold; text: (Theme.apps[win.app] || ["This app", ""])[0] + " could not open" }
            Muted { width: parent.width; horizontalAlignment: Text.AlignHCenter; size: 13; text: "Your progress is safe. Try again, and if it still fails, tell your parent." }
            Cta {
                anchors.horizontalCenter: parent.horizontalCenter
                label: "Try again"
                onClicked: {
                    var was = page.source
                    page.source = ""
                    sh.forgetScreens()
                    page.source = was
                }
            }
        }
    }

    // the edge: a hairline all round
    Rectangle { visible: !win.maxed; anchors.fill: parent; radius: win.corner; color: "transparent"; border.width: 1; border.color: Theme.line2; antialiasing: true }

    // resizing from the edges and corners (Qt.TopEdge 1, Left 2, Right 4, Bottom 8)
    Repeater {
        model: win.maxed ? [] : [[2], [4], [8], [1], [10], [12]]
        MouseArea {
            readonly property int e: modelData[0]
            width: e === 2 || e === 4 ? 5 : e === 8 || e === 1 ? win.width - 40 : 14
            height: e === 2 || e === 4 ? win.height - 40 : e === 8 || e === 1 ? 4 : 14
            x: (e & 2) ? 0 : (e & 4) ? win.width - width : 20
            y: (e & 8) ? win.height - height : (e & 1) ? 0 : 20
            cursorShape: e === 2 || e === 4 ? Qt.SizeHorCursor : e === 8 || e === 1 ? Qt.SizeVerCursor : e === 10 ? Qt.SizeBDiagCursor : Qt.SizeFDiagCursor
            onPressed: sh.winResize(win.app, e)
        }
    }
}
