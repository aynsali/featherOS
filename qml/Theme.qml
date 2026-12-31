// Colours, words and small helpers shared by every screen.
pragma Singleton
import QtQuick

QtObject {
    // Material 3 colour roles, in dark and light. Each wallpaper brings its own tonal set, as Android does.
    readonly property bool light: S.mode === "light"
    // surface, container, container high, container highest, on surface, on surface variant, outline, outline variant,
    // primary, on primary, primary container, on it, secondary container, on it, tertiary container, on it
    readonly property var walls: light
        ? ({forest: ["#f5fbf3", "#eaf0e8", "#e4eae2", "#dee4dd", "#171d19", "#404942", "#707971", "#c0c9c0", "#1f6b48", "#ffffff", "#aaf2c6", "#005232", "#d0e8d8", "#364b3e", "#bfeaf6", "#214c57"],
            alpine: ["#f9f9ff", "#ededf4", "#e7e8ee", "#e2e2e9", "#191c20", "#44474e", "#74777f", "#c4c6d0", "#3b5ba9", "#ffffff", "#d9e2ff", "#21428f", "#dae2f9", "#3e4759", "#fbd7fc", "#573e5c"],
            meadow: ["#fff9ee", "#f4ede0", "#eee8da", "#e8e2d4", "#1e1b13", "#4b4739", "#7c7767", "#cdc6b4", "#6d5e0f", "#ffffff", "#f9e287", "#534600", "#eee2bc", "#4e472a", "#c5ecce", "#2c4e38"],
            dunes: ["#fff8f5", "#fcebe2", "#f6e5dc", "#f0dfd6", "#221a15", "#52443c", "#84746a", "#d7c3b8", "#8c4f26", "#ffffff", "#ffdbc7", "#6f3810", "#ffdbc7", "#5c4132", "#e3e8b5", "#444a22"]})
        : ({forest: ["#0f1511", "#1b211d", "#252b27", "#303632", "#dee4dd", "#c0c9c0", "#8a938b", "#404942", "#8ed5ab", "#003920", "#005232", "#aaf2c6", "#364b3e", "#d0e8d8", "#214c57", "#bfeaf6"],
            alpine: ["#111318", "#1d2024", "#282a2f", "#33353a", "#e2e2e9", "#c4c6d0", "#8e9099", "#44474e", "#b1c5ff", "#002c71", "#21428f", "#d9e2ff", "#3e4759", "#dae2f9", "#573e5c", "#fbd7fc"],
            meadow: ["#15130b", "#222017", "#2d2a21", "#38352b", "#e8e2d4", "#cdc6b4", "#969080", "#4b4739", "#dcc66e", "#393000", "#534600", "#f9e287", "#4e472a", "#eee2bc", "#2c4e38", "#c5ecce"],
            dunes: ["#19120d", "#261e19", "#312823", "#3d332d", "#f0dfd6", "#d7c3b8", "#9f8d83", "#52443c", "#ffb68c", "#522300", "#6f3810", "#ffdbc7", "#5c4132", "#ffdbc7", "#444a22", "#e3e8b5"]})
    // colours bought in the Fun Market take the place of the wallpaper's own primary
    readonly property var accents: light
        ? ({aurora: ["#006a65", "#ffffff", "#9df1ea", "#00504c"], ember: ["#a43c2b", "#ffffff", "#ffdad3", "#842516"], amethyst: ["#6750a4", "#ffffff", "#e9ddff", "#4f378a"], royal: ["#755b00", "#ffffff", "#ffdf90", "#584400"]})
        : ({aurora: ["#80d5ce", "#003734", "#00504c", "#9df1ea"], ember: ["#ffb4a5", "#640d04", "#842516", "#ffdad3"], amethyst: ["#cfbcff", "#381e72", "#4f378a", "#e9ddff"], royal: ["#eec148", "#3e2e00", "#584400", "#ffdf90"]})
    readonly property var w: walls[S.wall] || walls.forest
    readonly property var own: accents[S.accent] || null
    readonly property color frame: w[0]                      // surface
    readonly property color s1: w[1]                         // surface container
    readonly property color s2: w[2]                         // surface container high
    readonly property color s3: w[3]                         // surface container highest
    readonly property color text: w[4]
    readonly property color text2: w[5]
    readonly property color text3: w[6]
    readonly property color line2: w[7]                      // outline variant
    readonly property color line: tint(line2, 0.55)
    readonly property color accent: own ? own[0] : w[8]      // primary
    readonly property color accentText: own ? own[1] : w[9]
    readonly property color accentBox: own ? own[2] : w[10]  // primary container
    readonly property color accentBoxText: own ? own[3] : w[11]
    readonly property color tonal: w[12]                     // secondary container: tonal buttons, chosen tabs
    readonly property color tonalText: w[13]
    readonly property color third: w[14]                     // tertiary container
    readonly property color thirdText: w[15]
    readonly property color glass: s1                        // cards lying on the wallpaper
    readonly property color lesson: light ? "#d92e66" : "#ff5d8f"
    readonly property color streak: light ? "#c27700" : "#ffb547"
    readonly property color ringLessons: light ? "#4f9a00" : "#b4ff5a"
    readonly property color ringReading: light ? "#0a86b8" : "#5ad7ff"
    readonly property string skin: S.skin || "gold"
    // Material 3's emphasised and standard curves: things arrive quickly and settle, without bouncing
    readonly property var spring: [0.05, 0.7, 0.1, 1, 1, 1]
    readonly property var fast: [0.2, 0, 0, 1, 1, 1]
    readonly property var ease: [0.3, 0, 0.8, 0.15, 1, 1]

    readonly property var apps: Object.assign({}, core, sh.packageApps())   // packaged apps join the built-in ones
    readonly property var core: ({rewards: ["Rewards", "Levels and Fun Market"], academic: ["Academic", "School curriculum"], ilm: ["Ilm", "Deeni curriculum"], build: ["Build", "Skills and projects"], quran: ["Qur'an", "Daily reading"],
        code: ["Code", "Python studio"], notes: ["Notes", "Your writing"], files: ["Files", "Your folders"], terminal: ["Terminal", "Real Linux commands"],
        browser: ["Browser", "Allowed sites"], arena: ["Arena", "Bosses and challenges"], music: ["Music", "Your songs"], parent: ["Parent", "What your parent sees"],
        settings: ["Settings", "Wi-Fi, sound and display"], screentime: ["Screen Time", "Time, limits and study"], games: ["Games", "Puzzle and action"]})
    readonly property var coinName: ({g: "Gold", s: "Silver", b: "Bronze"})
    readonly property var spaces: [["home", "Home"], ["book", "Ilm"], ["build", "Build"], ["play", "Play"]]
    readonly property var shelves: [[], ["ilm", "academic", "quran", "notes", "files"], ["build", "code", "terminal", "files"], ["games", "arena", "rewards", "browser", "music"]]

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
