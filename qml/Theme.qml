// Colours, words and small helpers shared by every screen.
pragma Singleton
import QtQuick

QtObject {
    // the approved design's two appearances; each wallpaper brings its own frame, surfaces and accent
    readonly property bool light: S.mode === "light"
    readonly property var walls: light
        ? ({forest: ["#eef3f0", "#ffffff", "#e2eae5", "#0a7f54", "#ffffff"], alpine: ["#eef1f9", "#ffffff", "#e0e6f3", "#2256cf", "#ffffff"],
            meadow: ["#f5f2e8", "#ffffff", "#ebe5d2", "#855d00", "#ffffff"], dunes: ["#f9efea", "#ffffff", "#f0e0d8", "#ad4216", "#ffffff"]})
        : ({forest: ["#0a110e", "#141e19", "#1d2a23", "#4be3a0", "#04180f"], alpine: ["#0b0f1a", "#151b2b", "#212a42", "#8ab8ff", "#061330"],
            meadow: ["#12100a", "#1e1a10", "#2e2818", "#f4c95d", "#231a02"], dunes: ["#140c0d", "#211517", "#332123", "#ff9e72", "#2b0e03"]})
    readonly property var accents: light
        ? ({aurora: ["#087f76", "#ffffff"], ember: ["#b83a26", "#ffffff"], amethyst: ["#6b3fc4", "#ffffff"], royal: ["#80600a", "#ffffff"]})
        : ({aurora: ["#4fe0d8", "#032220"], ember: ["#ff8a70", "#2c0a03"], amethyst: ["#b79cff", "#170a3a"], royal: ["#ffd45e", "#2a1c00"]})
    readonly property var w: walls[S.wall] || walls.forest
    readonly property color frame: w[0]
    readonly property color s1: w[1]
    readonly property color s2: w[2]
    readonly property color accent: accents[S.accent] ? accents[S.accent][0] : w[3]
    readonly property color accentText: accents[S.accent] ? accents[S.accent][1] : w[4]
    readonly property color text: light ? "#101613" : "#f4f7f5"
    readonly property color text2: light ? "#525e58" : "#a7b3ad"
    readonly property color text3: light ? "#8a958f" : "#6d7a74"
    readonly property color line: light ? Qt.rgba(0.04, 0.12, 0.08, 0.09) : Qt.rgba(1, 1, 1, 0.09)
    readonly property color line2: light ? Qt.rgba(0.04, 0.12, 0.08, 0.16) : Qt.rgba(1, 1, 1, 0.16)
    readonly property color glass: light ? Qt.rgba(1, 1, 1, 0.76) : tint(frame, 0.8)   // cards lying on the wallpaper
    readonly property color lesson: light ? "#d92e66" : "#ff5d8f"
    readonly property color streak: light ? "#c27700" : "#ffb547"
    readonly property color ringLessons: light ? "#4f9a00" : "#b4ff5a"
    readonly property color ringReading: light ? "#0a86b8" : "#5ad7ff"
    readonly property string skin: S.skin || "gold"
    readonly property var spring: [0.38, 1.21, 0.22, 1, 1, 1]   // the approved design's three curves
    readonly property var fast: [0.42, 1.67, 0.21, 0.9, 1, 1]
    readonly property var ease: [0.34, 0.8, 0.34, 1, 1, 1]

    readonly property var apps: ({rewards: ["Rewards", "Levels and Fun Market"], academic: ["Academic", "School subjects"], ilm: ["Ilm", "Deeni subjects"], build: ["Build", "Skills and projects"], quran: ["Qur'an", "Daily reading"],
        code: ["Code", "Python studio"], notes: ["Notes", "Your writing"], files: ["Files", "Your folders"], terminal: ["Terminal", "Real Linux commands"],
        browser: ["Browser", "Allowed sites"], arena: ["Arena", "Bosses and challenges"], music: ["Music", "Your songs"], parent: ["Parent", "What your parent sees"],
        settings: ["Settings", "Wi-Fi, sound and display"], screentime: ["Screen Time", "Time, limits and study"], games: ["Games", "Puzzle and action"]})
    readonly property var spaces: [["home", "Home"], ["book", "Ilm"], ["build", "Build"], ["play", "Play"]]
    readonly property var shelves: [[], ["ilm", "academic", "quran", "notes", "files"], ["build", "code", "terminal", "files"], ["games", "arena", "rewards", "browser", "music"]]
    readonly property var coinName: ({g: "Gold", s: "Silver", b: "Bronze"})

    function tint(c, a) { return Qt.rgba(c.r, c.g, c.b, a) }
    function span(s) { return s < 60 ? Math.round(s) + " s" : Math.floor(s / 60) + " min " + Math.round(s % 60) + " s" }
    function hm(s) { var m = Math.max(0, Math.round(s / 60)); return m >= 60 ? Math.floor(m / 60) + " h " + (m % 60) + " min" : m + " min" }
    function time(t) { return Qt.formatTime(new Date(t * 1000), "HH:mm") }
    function date(t, f) { return new Date(t * 1000).toLocaleDateString(Qt.locale("en_GB"), f) }
    function ago(at) { var s = Math.max(0, M.now - at); return s < 90 ? "now" : s < 3600 ? Math.round(s / 60) + " min ago" : s < 86400 ? Math.round(s / 3600) + " h ago" : Math.round(s / 86400) + " d ago" }
    function coinWords(c) { return ["g", "s", "b"].filter(function (k) { return c && c[k] !== undefined }).map(function (k) { return c[k] + " " + coinName[k].toLowerCase() }).join(" and ") }
    // the parent's subjects: [icon, word] for each kind
    readonly property var kinds: ({academic: ["book", "Academic"], deeni: ["moon", "Deeni"], extra: ["spark", "Extra-curricular"]})
    // the next thing to learn on one path, or without one: the parent's subjects first, then the built-in paths
    function nextLesson(track) {
        var l = S.lessons || [], spare = null
        for (var i = 0; i < l.length; i++) {
            if (l[i].done || l[i].locked || (track && l[i].track !== track)) continue
            if (track || l[i].subject) return l[i]
            if (!spare) spare = l[i]
        }
        return spare
    }
    // every path, in order: the parent's first
    function tracks() {
        var l = S.lessons || [], seen = {}, own = [], built = []
        for (var i = 0; i < l.length; i++) {
            if (seen[l[i].track]) continue
            seen[l[i].track] = true
            var row = {track: l[i].track, name: l[i].subject || l[i].track, kind: l[i].kind || ""}
            if (l[i].subject) own.push(row); else built.push(row)
        }
        return own.concat(built)
    }
    function img(kind, name, extra) { return "image://art/" + kind + "/" + encodeURIComponent(name) + (extra ? "/" + encodeURIComponent(extra) : "") }
    function hex(c) { return ("" + c).slice(-6) }
    // every request: the answer goes to `done`, a refusal is said in the top bar (or goes to `failed`)
    function act(op, args, done, failed) {
        sh.call(op, args || {}, function (ok, data) {
            if (ok) { if (done) done(data) }
            else { sh.note(data); if (failed) failed(data) }
        })
    }
    function claim() { act("claim", {}, function (got) { var w = coinWords(got); if (w) sh.note("Claimed " + w + " coins") }) }
}
