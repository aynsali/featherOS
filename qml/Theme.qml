// Colours, words and small helpers shared by every screen.
pragma Singleton
import QtQuick

QtObject {
    // Material 3 colour roles. Every surface carries the wallpaper's own colour, as Android and Googlebook do:
    // one hue for each wallpaper, with a set of lightness steps for dark and for light. Made in OKLCH, where
    // equal steps look equal and the contrast between text and surface is the same for every hue.
    readonly property bool light: S.mode === "light"
    // Learning, games and Feather take their surfaces from the theme picked in Settings (ink, teal or graphite);
    // everything else takes its tint from the wallpaper.
    readonly property bool play: typeof PLAY !== "undefined" && PLAY
    readonly property var p: Reward.surface
    function mix(a, b, k) { var x = Qt.darker(a, 1.0), y = Qt.darker(b, 1.0); return Qt.rgba(x.r + (y.r - x.r) * k, x.g + (y.g - x.g) * k, x.b + (y.b - x.b) * k, 1) }
    readonly property var walls: ({dusk: [289, 1.0], forest: [165, 0.7], alpine: [255, 0.85], meadow: [100, 0.6], dunes: [48, 0.65]})
    // colours bought in the Fun Market take the place of the wallpaper's own primary
    readonly property var accents: ({aurora: [192, 1.0], ember: [32, 1.1], amethyst: [305, 1.1], royal: [85, 1.0]})
    readonly property var w: walls[S.wall] || walls.dusk
    readonly property real hue: w[0]
    readonly property real rich: w[1]
    readonly property var own: accents[S.accent] || null
    readonly property real primary: own ? own[0] : hue
    readonly property real primaryRich: own ? own[1] : rich

    // lightness, chroma and hue to a colour; chroma is lowered until the screen can show it
    function ok(L, C, H) {
        var h = H * Math.PI / 180, r = 0, g = 0, b = 0
        for (var i = 0; i < 12; i++) {
            var A = C * Math.cos(h), B = C * Math.sin(h)
            var l = Math.pow(L + 0.3963377774 * A + 0.2158037573 * B, 3), m = Math.pow(L - 0.1055613458 * A - 0.0638541728 * B, 3), s = Math.pow(L - 0.0894841775 * A - 1.2914855480 * B, 3)
            r = 4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s
            g = -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s
            b = -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s
            if (r >= -0.001 && r <= 1.001 && g >= -0.001 && g <= 1.001 && b >= -0.001 && b <= 1.001) break
            C *= 0.86
        }
        function gamma(x) { x = Math.max(0, Math.min(1, x)); return x <= 0.0031308 ? 12.92 * x : 1.055 * Math.pow(x, 1 / 2.4) - 0.055 }
        return Qt.rgba(gamma(r), gamma(g), gamma(b), 1)
    }
    function role(dL, dC, lL, lC, turn) { return ok(light ? lL : dL, (light ? lC : dC) * rich, hue + (turn || 0)) }
    function lead(dL, dC, lL, lC) { return ok(light ? lL : dL, (light ? lC : dC) * primaryRich, primary) }

    readonly property color frame: play ? p.bg : role(0.198, 0.070, 0.935, 0.028)     // the shelf, the edge of the screen
    readonly property color s1: play ? p.bg : role(0.228, 0.083, 0.958, 0.020)        // a window: title bar and side list
    readonly property color s2: play ? p.card : role(0.303, 0.097, 0.992, 0.006)        // the panel the content sits on
    readonly property color s3: play ? p.raised : role(0.362, 0.104, 0.925, 0.035)        // cards, fields and rows on the panel
    readonly property color inset: play ? mix(p.bg, p.raised, 0.6) : role(0.255, 0.088, 0.945, 0.026)     // a search pill set into the panel
    readonly property color sel: play ? p.sel : lead(0.420, 0.160, 0.875, 0.085)       // the chosen row in a side list
    readonly property color widget: play ? p.card : role(0.335, 0.160, 0.905, 0.066)    // cards on the wallpaper
    readonly property color text: play ? p.text : role(0.955, 0.012, 0.225, 0.035)
    readonly property color text2: play ? p.text2 : role(0.825, 0.040, 0.430, 0.052)
    readonly property color text3: play ? mix(p.text2, p.card, 0.22) : role(0.700, 0.055, 0.540, 0.055)
    readonly property color line2: play ? p.line : role(0.440, 0.085, 0.840, 0.045)     // outline variant
    readonly property color line: tint(line2, 0.55)
    readonly property bool losing: ((S.salah || {}).missed || []).length > 0   // a missed prayer: coins and XP go down
    readonly property color goldInk: light ? "#7d5a06" : "#f2cf6a"   // words that say a step is gold
    readonly property color accent: play ? p.accent : lead(0.835, 0.105, 0.480, 0.170)    // primary
    readonly property color accentText: play ? p.accentText : lead(0.260, 0.110, 0.995, 0.004)
    readonly property color accentBox: play ? p.sel : lead(0.430, 0.150, 0.900, 0.070)
    readonly property color accentBoxText: play ? p.text : lead(0.940, 0.035, 0.300, 0.120)
    readonly property color tonal: play ? mix(p.raised, p.line, 0.7) : role(0.420, 0.110, 0.905, 0.058)     // secondary container: quiet buttons
    readonly property color tonalText: play ? p.text : role(0.940, 0.035, 0.300, 0.100)
    readonly property color third: play ? p.sel : role(0.430, 0.095, 0.915, 0.062, 60)
    readonly property color thirdText: play ? p.text : role(0.940, 0.045, 0.320, 0.090, 60)
    readonly property color glass: widget
    // The home widgets, without edges. "card" (the usual one): the wallpaper's own tone, the next lesson on a card in
    // the accent. "glass": the wallpaper itself, blurred once and tinted.
    readonly property bool frosted: S.widgets === "glass"
    function wp(dL, dC, lL, lC) { return ok(light ? lL : dL, (light ? lC : dC) * rich, hue) }
    readonly property color wCard: frosted ? (light ? Qt.rgba(1, 1, 1, 0.70) : tint(wp(0.17, 0.060, 0, 0), 0.52)) : wp(0.275, 0.050, 0.978, 0.014)
    readonly property color wText: light ? wp(0, 0, 0.220, 0.035) : "#f7f8fc"
    readonly property color wText2: frosted ? wp(0.915, 0.020, 0.330, 0.050) : wp(0.820, 0.038, 0.400, 0.050)
    readonly property color wTrack: frosted ? (light ? Qt.rgba(0, 0, 0, 0.11) : Qt.rgba(1, 1, 1, 0.15)) : wp(0.370, 0.065, 0.910, 0.035)
    readonly property color wLead: ok(light ? 0.885 : 0.455, (light ? 0.075 : 0.140) * primaryRich, primary)
    readonly property color wLeadText: light ? ok(0.23, 0.085 * primaryRich, primary) : "#ffffff"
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
    readonly property var core: ({rewards: ["Feather", "Profile, market and tokens"], academic: ["Academic", "School curriculum"], ilm: ["Ilm", "Deeni curriculum"], build: ["Build", "Skills and projects"], quran: ["Qur'an", "Daily reading"],
        code: ["Code", "Python studio"], notes: ["Notes", "Your writing"], files: ["Files", "Your folders"], terminal: ["Terminal", "Real Linux commands"],
        browser: ["Browser", "Allowed sites"], arena: ["Arena", "Bosses and challenges"], audio: ["Audio", "Sounds your parent allows"], parent: ["Parent", "What your parent sees"],
        settings: ["Settings", "Wi-Fi, sound and display"], screentime: ["Screen Time", "Time, limits and study"], games: ["Games", "Puzzle and action"]})
    readonly property var coinName: ({g: "Gold", s: "Silver", b: "Bronze"})

    // the parent's switches and study mode decide what is shown at all
    function allowed(id) { var on = S.apps_on; return !on || on.indexOf(id) >= 0 }
    function tint(c, a) { var k = Qt.darker(c, 1.0); return Qt.rgba(k.r, k.g, k.b, a) }   // a colour or its "#rrggbb"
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
    function tierOf(rank) { return ["bronze", "silver", "gold", "sapphire", "emerald", "diamond", "ultimate"][Math.max(0, Math.min(6, Math.floor((rank || 0) / 6)))] }
    function claim(done) { act("claim", {}, function (got) { var w = coinWords(got); if (w) sh.note("Claimed " + w + " coins"); if (done) done(got) }) }
}
