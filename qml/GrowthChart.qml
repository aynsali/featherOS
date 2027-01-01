// This week's growth, day by day, over last week's in faint, with the reward lines. Painted only when it changes.
import QtQuick
import "."

Item {
    id: chart
    readonly property var g: (S.journey || {}).growth || ({week: [], last: [], tiers: [], base: 60})
    readonly property real peak: {
        var m = 10
        g.week.concat(g.last).forEach(function (v) { m = Math.max(m, v) })
        if (g.rewards) g.tiers.forEach(function (t) { m = Math.max(m, t.need) })
        return Math.ceil(m * 1.08 / 10) * 10
    }
    property color ink: Theme.accent
    property color faint: Theme.text3
    property color grid: Theme.line2
    property color words: Theme.text3
    property color today: Theme.text
    property bool simple: false     // one reward line, the next one, and no numbers down the side
    readonly property var rewards: !g.rewards || !g.tiers.length ? [] : !simple ? g.tiers : [g.tiers.filter(function (t) { return !t.got })[0] || g.tiers[g.tiers.length - 1]]
    readonly property string sig: JSON.stringify([g.week, g.last, g.tiers, g.rewards, "" + ink, width, height])
    onSigChanged: plot.requestPaint()
    Canvas {
        id: plot
        x: chart.simple ? 0 : 30; width: parent.width - (chart.simple ? 4 : 34); height: parent.height - 18
        function px(i) { return 6 + i * (width - 12) / 6 }
        function py(v) { return height - 4 - v / chart.peak * (height - 12) }
        function curve(c, list) {
            c.beginPath(); c.moveTo(px(0), py(list[0]))
            for (var i = 1; i < list.length; i++) {
                var mid = (px(i - 1) + px(i)) / 2
                c.bezierCurveTo(mid, py(list[i - 1]), mid, py(list[i]), px(i), py(list[i]))
            }
        }
        onPaint: {
            var c = getContext("2d")
            c.reset(); c.lineCap = "round"; c.lineJoin = "round"
            c.strokeStyle = "" + chart.grid; c.lineWidth = 1
            c.beginPath(); c.moveTo(0, py(0)); c.lineTo(width, py(0)); c.stroke()
            chart.rewards.forEach(function (t) {
                    c.strokeStyle = t.got ? "#e8bc45" : "" + chart.grid; c.lineWidth = t.got ? 1.5 : 1
                    for (var x = 0; x < width; x += 9) { c.beginPath(); c.moveTo(x, py(t.need)); c.lineTo(x + 4, py(t.need)); c.stroke() }
                })
            if (chart.g.last.length) { c.strokeStyle = "" + chart.faint; c.lineWidth = 2; curve(c, chart.g.last); c.stroke() }
            var w = chart.g.week
            if (!w.length) return
            curve(c, w); c.lineTo(px(w.length - 1), py(0)); c.lineTo(px(0), py(0)); c.closePath()
            c.fillStyle = "" + Theme.tint(chart.ink, 0.18); c.fill()
            curve(c, w); c.strokeStyle = "" + chart.ink; c.lineWidth = 3.5; c.stroke()
            c.fillStyle = "" + chart.ink
            c.beginPath(); c.arc(px(w.length - 1), py(w[w.length - 1]), 5.5, 0, 6.3); c.fill()
        }
    }
    Repeater {   // the reward names, on their lines
        model: chart.rewards
        Muted {
            x: chart.simple ? 6 : 34; y: plot.py(modelData.need) - 14; size: 9
            text: modelData.name + " " + modelData.need + (modelData.got ? " ✓" : "")
            color: modelData.got ? Theme.goldInk : Theme.text3
        }
    }
    Repeater { model: chart.simple ? [] : [0, chart.peak / 2, chart.peak]; Muted { x: 0; width: 26; horizontalAlignment: Text.AlignRight; y: plot.py(modelData) - 7; size: 9; text: Math.round(modelData) } }
    Repeater {
        model: ["Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"]
        Muted { x: plot.x + plot.px(index) - width / 2; y: plot.height + 3; size: 9; text: modelData; color: index === chart.g.week.length - 1 ? chart.today : chart.words }
    }
}
