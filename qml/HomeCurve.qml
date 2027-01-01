// This week's growth over last week's, as two lines. Painted only when a number changes.
import QtQuick
import "."

Canvas {
    id: hc
    property real u: 1
    readonly property var g: (S.journey || {}).growth || ({week: [], last: []})
    property color ink: Reward.xp.bar
    property color faint: Theme.tint(Theme.wText2, 0.55)
    readonly property string sig: JSON.stringify([g.week, g.last, "" + ink, "" + faint, width, height])
    onSigChanged: requestPaint()
    onPaint: {
        var c = getContext("2d"), m = 10, r = 5 * u, w = g.week || [], l = g.last || []
        c.reset(); c.lineCap = "round"; c.lineJoin = "round"
        w.concat(l).forEach(function (v) { m = Math.max(m, v) })
        function px(i) { return r + i * (hc.width - 2 * r) / 6 }
        function py(v) { return hc.height - 3 - v / m * (hc.height - r - 4) }
        function curve(list) {
            c.beginPath(); c.moveTo(px(0), py(list[0]))
            for (var i = 1; i < list.length; i++) { var mid = (px(i - 1) + px(i)) / 2; c.bezierCurveTo(mid, py(list[i - 1]), mid, py(list[i]), px(i), py(list[i])) }
        }
        if (l.length) { c.strokeStyle = "" + faint; c.lineWidth = 2 * u; curve(l); c.stroke() }
        if (!w.length) return
        curve(w); c.lineTo(px(w.length - 1), hc.height); c.lineTo(px(0), hc.height); c.closePath()
        c.fillStyle = "" + Theme.tint(ink, 0.18); c.fill()
        curve(w); c.strokeStyle = "" + ink; c.lineWidth = 3.5 * u; c.stroke()
        c.fillStyle = "" + ink; c.beginPath(); c.arc(px(w.length - 1), py(w[w.length - 1]), r, 0, 6.3); c.fill()
    }
}
