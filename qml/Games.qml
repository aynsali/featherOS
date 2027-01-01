// Games: game time, what is new, what was played, achievements. Only what the parent allows is listed.
// Puzzle games open in a window; an action game gets the whole computer, so it is confirmed first.
import QtQuick
import "."

Item {
    id: play
    property var asking: null   // the action game waiting for "Start"
    readonly property real gameSecs: S.game_left || 0
    readonly property var stats: S.game_stats || ({})
    readonly property var packs: {   // puzzle packages installed with Feather come first
        var all = sh.packageApps(), out = [], on = S.apps_on   // read, so a switch redraws the list
        for (var id in all)
            if (sh.package(id).type === "game" && Theme.allowed(id)) out.push({id: id, name: all[id][0], note: all[id][1], tag: "puzzle", packed: true})
        return out
    }
    // The Puzzles package holds three games. Each is shown with its own picture and logo, and opens by itself.
    readonly property string puzzleDir: Theme.allowed("puzzles") && sh.package("puzzles").qml ? sh.package("puzzles").qml.replace(/[^\/]*$/, "art/") : ""
    readonly property var daily: puzzleDir === "" ? [] : [{id: "nests", name: "Nests"}, {id: "daynight", name: "Day & Night"}, {id: "flight", name: "Flight Path"}]
    function tookFor(id) { var t = (S.puzzles || {})[id]; return t === undefined ? "" : Math.floor(t / 60) + ":" + ("0" + Math.floor(t % 60)).slice(-2) }
    readonly property var installed: S.games || []
    readonly property var puzzles: packs.concat(installed.filter(function (g) { return g.tag === "puzzle" }))
    readonly property var actions: installed.filter(function (g) { return g.tag === "action" })
    readonly property var recent: puzzles.concat(actions).filter(function (g) { return !!stats[g.name] && !(g.packed && g.id === "puzzles" && daily.length) })
        .sort(function (a, b) { return stats[b.name].last - stats[a.name].last }).slice(0, 4)
    readonly property int solvedToday: Object.keys(S.puzzles || {}).length
    readonly property real totalSeconds: Object.keys(stats).reduce(function (n, k) { return n + stats[k].seconds }, 0)
    readonly property int mostDays: Object.keys(stats).reduce(function (n, k) { return Math.max(n, stats[k].days) }, 0)
    readonly property var badges: [
        {title: "First game", how: "Play any game", have: Math.min(1, totalSeconds > 0 ? 1 : 0), need: 1, icon: "star"},
        {title: "Puzzle solver", how: "Solve 10 puzzles", have: Math.min(10, S.puzzles_solved || 0), need: 10, icon: "spark"},
        {title: "Puzzle master", how: "Solve 100 puzzles", have: Math.min(100, S.puzzles_solved || 0), need: 100, icon: "trophy"},
        {title: "Full set", how: "Solve all three today", have: Math.min(3, solvedToday), need: 3, icon: "target"},
        {title: "Regular", how: "Play one game on 5 days", have: Math.min(5, mostDays), need: 5, icon: "calendar"}]

    function playedText(g) { var s = stats[g.name]; return s ? Theme.span(s.seconds) + " played" : "Not played yet" }
    function start(g) {
        if (g.packed) return sh.open(g.id)
        if (g.tag === "action") { asking = g; return }
        Theme.act("game_start", {id: g.id}, function () {})
    }
    function hueOf(name) { var h = 0; for (var i = 0; i < name.length; i++) h = (h * 31 + name.charCodeAt(i)) % 360; return h }

    component Heading: Label { size: 16; font.weight: Font.DemiBold }
    component Poster: Item {   // a game's picture: its own icon for a package, a coloured card for the rest
        id: poster
        property var game
        property int round: 22
        Rectangle {
            anchors.fill: parent; radius: poster.round
            color: Theme.ok(Theme.light ? 0.86 : 0.45, 0.11, play.hueOf(poster.game.name))
        }
        Art { visible: !!poster.game.packed; anchors.centerIn: parent; size: Math.min(parent.width, parent.height) * 0.6; source: poster.game.packed ? Theme.img("app", poster.game.id) : "" }
        Gl { visible: !poster.game.packed; anchors.centerIn: parent; size: Math.min(parent.width, parent.height) * 0.45; name: "gamepad"; color: Theme.ok(Theme.light ? 0.35 : 0.95, 0.07, play.hueOf(poster.game.name)) }
    }
    component Tile: Tap {
        id: tile
        property var game
        readonly property bool open: S.game_running === game.name
        width: 156; height: 176; ringRadius: 22
        enabled: play.gameSecs > 0 && !S.game_running
        opacity: enabled || open ? 1 : 0.5
        onClicked: play.start(game)
        Poster { width: parent.width; height: 116; game: tile.game; scale: tile.pressed ? 0.96 : 1; Behavior on scale { NumberAnimation { duration: 90 } } }
        Label { x: 4; y: 124; width: parent.width - 8; text: tile.game.name; size: 13; font.weight: Font.DemiBold; elide: Text.ElideRight }
        Muted { x: 4; y: 146; width: parent.width - 8; text: tile.open ? "Open now" : play.playedText(tile.game); size: 11.5; elide: Text.ElideRight }
    }

    component Daily: Tap {   // one of today's three puzzles
        id: day
        property var part
        readonly property string took: play.tookFor(part.id)
        width: 236; height: 204; ringRadius: 22
        enabled: play.gameSecs > 0 || took !== ""
        opacity: enabled ? 1 : 0.5
        Accessible.name: part.name + (took ? ", solved in " + took : "")
        onClicked: sh.open("puzzles", part.id)
        Image { width: parent.width; height: Math.round(width * 200 / 330); sourceSize: Qt.size(width, height); source: play.puzzleDir + "scene-" + day.part.id + ".png" }
        Rectangle {
            x: 12; y: 118; width: 44; height: 44; radius: 22; color: Theme.s1
            Rectangle { anchors.centerIn: parent; width: 38; height: 38; radius: 19; color: "#ffffff" }
            Image { anchors.centerIn: parent; width: 36; height: 36; sourceSize: Qt.size(36, 36); source: play.puzzleDir + "logo-" + day.part.id + ".png" }
        }
        Label { x: 64; y: 149; width: parent.width - 68; text: day.part.name; size: 14; font.weight: Font.DemiBold; elide: Text.ElideRight }
        Row {
            x: 64; y: 170; spacing: 5
            Gl { visible: day.took !== ""; anchors.verticalCenter: parent.verticalCenter; size: 14; name: "check"; color: Reward.done.bar }
            Muted { anchors.verticalCenter: parent.verticalCenter; text: day.took !== "" ? "Solved in " + day.took : "Today's is waiting"; size: 12 }
        }
    }

    Flickable {
        anchors.fill: parent
        anchors.leftMargin: 20; anchors.rightMargin: 20
        contentHeight: page.height + 24
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        Column {
            id: page
            width: parent.width
            y: 4
            spacing: 14

            // game time, always in sight at the top
            Rectangle {
                width: parent.width; height: 68; radius: 24; color: Theme.s2
                Gl { x: 22; anchors.verticalCenter: parent.verticalCenter; size: 24; name: "clock"; color: Theme.accent }
                Label { x: 60; y: 13; text: (play.gameSecs > 0 ? Theme.hm(play.gameSecs) + " of game time" : "No game time left") + (!!S.maxima && S.maxima.game_week_left >= 0 ? " · " + Theme.hm(S.maxima.game_week_left) + " left this week" : ""); size: 17; font.weight: Font.DemiBold }
                Muted { x: 60; y: 40; text: play.gameSecs > 0 ? "It counts only while a game is open." : "Get a game pass in the Feather app."; size: 12 }
                Cta { anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter; label: "Get more"; onClicked: sh.open("rewards"); visible: Theme.allowed("rewards") }
            }

            // the featured game
            Tap {
                id: hero
                visible: play.packs.length > 0
                readonly property var game: play.packs[0] || ({id: "", name: "", note: "", packed: true})
                width: parent.width; height: 176; ringRadius: 28
                enabled: play.gameSecs > 0
                onClicked: play.start(game)
                Rectangle { anchors.fill: parent; radius: 28; color: Theme.tonal }
                Label { x: 24; y: 24; text: hero.game.name; size: 28; font.weight: Font.Bold; color: Theme.tonalText }
                Label { x: 24; y: 66; width: parent.width - 220; text: hero.game.note; size: 14; color: Theme.tonalText; elide: Text.ElideRight }
                Label { x: 24; y: 90; text: play.solvedToday + " of 3 solved today"; size: 13; color: Theme.tonalText; opacity: 0.8 }
                Cta { x: 24; y: 120; icon: "play"; label: play.gameSecs > 0 ? "Play" : "No game time"; onClicked: play.start(hero.game) }
                Row {   // Puzzles: today's three, with a tick on the solved ones
                    visible: hero.game.id === "puzzles" && play.daily.length > 0
                    anchors.right: parent.right; anchors.rightMargin: 30; anchors.verticalCenter: parent.verticalCenter; spacing: 16
                    Repeater {
                        model: parent.visible ? play.daily : []
                        Item {
                            required property var modelData
                            width: 96; height: 96
                            Rectangle { anchors.fill: parent; radius: 48; color: "#ffffff" }
                            Image { anchors.centerIn: parent; width: 90; height: 90; sourceSize: Qt.size(90, 90); source: play.puzzleDir + "logo-" + parent.modelData.id + ".png" }
                            Rectangle {
                                visible: play.tookFor(parent.modelData.id) !== ""
                                anchors.right: parent.right; anchors.bottom: parent.bottom; width: 32; height: 32; radius: 16; color: Theme.tonal
                                Rectangle { anchors.centerIn: parent; width: 26; height: 26; radius: 13; color: Reward.done.fill }
                                Gl { anchors.centerIn: parent; size: 16; name: "check"; color: Reward.done.onFill }
                            }
                        }
                    }
                }
                Art { visible: !(hero.game.id === "puzzles" && play.daily.length > 0); anchors.right: parent.right; anchors.rightMargin: 34; anchors.verticalCenter: parent.verticalCenter; size: 128; source: hero.game.id ? Theme.img("app", hero.game.id) : "" }
            }

            Heading { visible: play.recent.length > 0; text: "Continue playing" }
            Flow {
                visible: play.recent.length > 0
                width: parent.width; spacing: 14
                Repeater { model: play.recent; Tile { game: modelData } }
            }

            Heading { visible: play.daily.length > 0; text: "Today's puzzles" }
            Flow {
                visible: play.daily.length > 0
                width: parent.width; spacing: 18
                Repeater { model: play.daily; Daily { required property var modelData; part: modelData } }
            }

            readonly property var others: play.puzzles.filter(function (g) { return !(g.packed && g.id === "puzzles" && play.daily.length) })
            Heading { visible: page.others.length > 0; text: play.daily.length ? "More puzzle games" : "Puzzle games" }
            Flow {
                visible: page.others.length > 0
                width: parent.width; spacing: 14
                Repeater { model: page.others; Tile { game: modelData } }
            }

            Heading { visible: play.actions.length > 0; text: "Action games" }
            Muted { visible: play.actions.length > 0; width: parent.width; text: "Feather closes while you play and comes back after. Super + Esc ends a game."; size: 12.5 }
            Flow {
                width: parent.width; spacing: 14
                Repeater { model: play.actions; Tile { game: modelData } }
            }
            Muted { visible: play.puzzles.length + play.actions.length === 0; width: parent.width; text: "No games yet. Your parent chooses which ones show here." }

            Heading { text: "Achievements" }
            Flow {
                width: parent.width; spacing: 10
                Repeater {
                    model: play.badges
                    Rectangle {
                        readonly property bool got: modelData.have >= modelData.need
                        width: 244; height: 72; radius: 22; color: Theme.s2
                        Rectangle {
                            x: 12; anchors.verticalCenter: parent.verticalCenter; width: 46; height: 46; radius: 23
                            color: parent.got ? Theme.accent : Theme.s3
                            Gl { anchors.centerIn: parent; size: 22; name: modelData.icon; color: parent.parent.got ? Theme.accentText : Theme.text3 }
                        }
                        Label { x: 70; y: 13; width: parent.width - 80; text: modelData.title; size: 13; font.weight: Font.DemiBold; elide: Text.ElideRight }
                        Muted { x: 70; y: 33; width: parent.width - 80; text: modelData.how; size: 11; elide: Text.ElideRight }
                        Rectangle {
                            x: 70; y: 55; width: parent.width - 86; height: 5; radius: 2.5; color: Theme.s3
                            Rectangle { width: parent.width * modelData.have / modelData.need; height: 5; radius: 2.5; color: Theme.accent }
                        }
                    }
                }
            }
        }
    }

    // the warning before an action game
    Rectangle {
        anchors.fill: parent
        visible: !!play.asking
        color: "#b0000000"
        MouseArea { anchors.fill: parent; onClicked: play.asking = null }
        Rectangle {
            anchors.centerIn: parent
            width: Math.min(420, parent.width - 40); height: card.height + 48; radius: 28; color: Theme.s2
            MouseArea { anchors.fill: parent }
            Column {
                id: card
                x: 24; y: 24; width: parent.width - 48; spacing: 12
                Label { width: parent.width; text: play.asking ? "Start " + play.asking.name + "?" : ""; size: 20; font.weight: Font.DemiBold; elide: Text.ElideRight }
                Muted { width: parent.width; text: "Feather and every other app close while you play, so save your work first. Your game time counts down, with a warning two minutes before it ends."; wrapMode: Text.WordWrap; size: 13 }
                Row {
                    anchors.right: parent.right; spacing: 10
                    Cta { label: "Not now"; ghost: true; onClicked: play.asking = null }
                    GameButton { meaning: "xp"; implicitHeight: 48; icon: "play"; label: "Start"; onClicked: { var g = play.asking; play.asking = null; Theme.act("game_start", {id: g.id}, function () {}) } }
                }
            }
        }
    }
}
