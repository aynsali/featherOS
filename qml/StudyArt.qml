// What the study builds: a shelf of books (Academic), a mosaic of eight-point stars (Ilm) or a tower of blocks (Build).
import QtQuick
import "."

Canvas {
    id: art
    property var st
    property var chapters: []    // Academic: [{title, done, total, waiting}]
    property int count: 0        // things finished
    property int waiting: 0      // ticked, not yet approved
    readonly property real tall: st.kind === "academic" ? 244 : st.kind === "ilm" ? 216 : 252
    implicitHeight: width * tall / 500
    antialiasing: true
    readonly property string key: JSON.stringify([chapters, count, waiting, "" + st.accent, "" + Theme.text2, "" + st.card])
    onKeyChanged: requestPaint()
    onWidthChanged: requestPaint()
    onCountChanged: if (available) pop.restart()
    SequentialAnimation {
        id: pop
        NumberAnimation { target: art; property: "scale"; to: 1.035; duration: 180; easing.type: Easing.OutQuad }
        NumberAnimation { target: art; property: "scale"; to: 1; duration: 420; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring }
    }

    function poly(c, pts) {
        c.beginPath()
        c.moveTo(pts[0][0], pts[0][1])
        for (var i = 1; i < pts.length; i++) c.lineTo(pts[i][0], pts[i][1])
        c.closePath()
    }
    function box(c, x, y, w, h, r) { c.beginPath(); c.roundedRect(x, y, w, h, r, r) }
    function star(cx, cy, r) {
        var p = []
        for (var i = 0; i < 16; i++) { var a = Math.PI / 8 * i, m = i % 2 ? r * 0.76 : r; p.push([cx + m * Math.cos(a), cy + m * Math.sin(a)]) }
        return p
    }

    function shelf(c) {
        var tones = [st.kind === "academic" ? st.accent : "#7ea2ff", "#e2a23a", "#d9607c", "#35b08a"]
        var books = chapters.slice(-7), n = Math.max(books.length, 4)
        var w = Math.min(74, Math.floor(440 / n) - 10), x = 34
        c.textAlign = "center"
        c.font = "11px Roboto"
        for (var i = 0; i < books.length; i++) {
            var b = books[i], t = b.total || 1, h = 150 + ((i * 37) % 3) * 16, y = 214 - h, k = tones[i % 4]
            var fill = h * b.done / t, wait = h * b.waiting / t
            c.fillStyle = st.card
            box(c, x, y, w, h, 7); c.fill()
            c.save(); box(c, x, y, w, h, 7); c.clip()
            c.fillStyle = k; c.fillRect(x, 214 - fill, w, fill)
            c.globalAlpha = 0.32; c.fillRect(x, 214 - fill - wait, w, wait)
            c.restore()
            c.strokeStyle = k; c.lineWidth = 1.5; box(c, x, y, w, h, 7); c.stroke()
            var whole = b.total > 0 && b.done === b.total
            c.fillStyle = whole ? "#f5d37c" : k
            c.fillRect(x + 8, y + 12, w - 16, 3)
            c.globalAlpha = 0.5; c.fillRect(x + 8, y + 19, w - 16, 3); c.globalAlpha = 1
            c.fillStyle = Theme.text2
            c.fillText(b.title.length > 11 ? b.title.slice(0, 10) + "…" : b.title, x + w / 2, 234)
            x += w + 12
        }
        c.strokeStyle = Theme.line2; c.lineWidth = 1.5
        for (var j = books.length; j < 4; j++) { box(c, x, 84, w, 130, 7); c.stroke(); x += w + 12 }
        c.fillStyle = Theme.line2
        box(c, 16, 214, 468, 7, 3.5); c.fill()
    }

    function mosaic(c) {
        var pos = []
        for (var r = 0; r < 4; r++) for (var col = 0; col < 9; col++) pos.push([58 + col * 48, 36 + r * 48])
        pos.sort(function (a, b) { return Math.hypot(a[0] - 250, (a[1] - 108) * 1.4) - Math.hypot(b[0] - 250, (b[1] - 108) * 1.4) })
        // past a full panel the mosaic starts over, above a line of finished panels
        var done = count > 0 ? (count - 1) % 36 + 1 : 0, wait = waiting
        for (var i = 0; i < pos.length; i++) {
            var x = pos[i][0], y = pos[i][1]
            if (i < done) {
                c.fillStyle = i % 3 ? "#2fbf98" : "#e8c170"; poly(c, star(x, y, 23)); c.fill()
                c.strokeStyle = "#06241d"; c.lineWidth = 1.5; poly(c, star(x, y, 10)); c.stroke()
            } else if (i < done + wait) {
                c.fillStyle = "rgba(232,193,112,0.18)"; poly(c, star(x, y, 22)); c.fill()
                c.strokeStyle = "#e8c170"; c.lineWidth = 2.4; poly(c, star(x, y, 22)); c.stroke()
            } else {
                c.strokeStyle = "rgba(255,255,255,0.16)"; c.lineWidth = 1.2; poly(c, star(x, y, 22)); c.stroke()
            }
            c.fillStyle = "rgba(232,193,112,0.25)"
            poly(c, [[x + 24, y - 5], [x + 29, y], [x + 24, y + 5], [x + 19, y]]); c.fill()
        }
        for (var f = 0; f < Math.min(12, Math.floor(Math.max(0, count - 1) / 36)); f++) { c.fillStyle = "#e8c170"; poly(c, star(20 + f * 18, 12, 7)); c.fill() }
    }

    function tower(c) {
        var slots = []
        for (var z = 0; z < 3; z++) for (var yy = 0; yy < 3; yy++) for (var xx = 0; xx < 6 - z; xx++) slots.push([xx, yy, z])
        slots.sort(function (a, b) { return (a[0] + a[1] * 0.9 + a[2] * 1.6) - (b[0] + b[1] * 0.9 + b[2] * 1.6) })
        var W = 29, H = 16.5, D = 27, ox = 206, oy = 108
        function iso(x, y, z) { return [ox + (x - y) * W, oy + (x + y) * H - z * D] }
        c.strokeStyle = "rgba(255,255,255,0.14)"; c.lineWidth = 1
        c.beginPath()
        for (var i = 0; i <= 6; i++) { var a = iso(i, 0, 0), b = iso(i, 3, 0); c.moveTo(a[0], a[1] - H); c.lineTo(b[0], b[1] - H) }
        for (var j = 0; j <= 3; j++) { var d = iso(0, j, 0), e = iso(6, j, 0); c.moveTo(d[0], d[1] - H); c.lineTo(e[0], e[1] - H) }
        c.stroke()
        var tones = [["#ffb59a", "#ff7a45", "#c9501f"], ["#cfc2ff", "#8f74ff", "#5d42d1"], ["#a9ece5", "#3fc4b7", "#238c83"], ["#ffe3a3", "#f2bd3d", "#b98a14"]]
        // a finished tower stays as a gold mark and a new one begins
        var done = count > 0 ? (count - 1) % slots.length + 1 : 0, total = Math.min(slots.length, done + waiting)
        var placed = []
        for (var k = 0; k < total; k++) placed.push({s: slots[k], k: k, wait: k >= done})
        placed.sort(function (p, q) { return p.s[2] - q.s[2] || (p.s[0] + p.s[1]) - (q.s[0] + q.s[1]) })
        c.lineJoin = "round"
        for (var n = 0; n < placed.length; n++) {
            var p = placed[n], at = iso(p.s[0], p.s[1], p.s[2]), x = at[0], y = at[1], t = tones[Math.floor(p.k / 3) % 4]
            var faces = [[[x, y - H - D], [x + W, y - D], [x, y + H - D], [x - W, y - D]],
                         [[x - W, y - D], [x, y + H - D], [x, y + H], [x - W, y]],
                         [[x + W, y - D], [x, y + H - D], [x, y + H], [x + W, y]]]
            for (var f = 0; f < 3; f++) {
                poly(c, faces[f])
                c.fillStyle = p.wait ? "rgba(255,255,255,0.07)" : t[f]; c.fill()
                c.strokeStyle = p.wait ? "#ffd27a" : "#1b1442"; c.lineWidth = p.wait ? 1.8 : 1; c.stroke()
            }
        }
        for (var g = 0; g < Math.min(12, Math.floor(Math.max(0, count - 1) / slots.length)); g++) { c.fillStyle = "#f2bd3d"; box(c, 14 + g * 16, 10, 11, 11, 3); c.fill() }
    }

    onPaint: {
        var c = getContext("2d")
        c.reset()
        c.scale(width / 500, width / 500)
        if (st.kind === "academic") shelf(c)
        else if (st.kind === "ilm") mosaic(c)
        else tower(c)
    }
}
