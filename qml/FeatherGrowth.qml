// The Feather app's growth page: this week against last, then the last three months with steps and hours apart.
import QtQuick
import "."

Column {
    id: gr
    spacing: 12
    readonly property var g: (S.journey || {}).growth || ({days: [], tiers: [], rewards: true})
    // the last thirteen weeks, oldest first: [steps, minutes]
    readonly property var weeks: {
        var out = [], d = g.days || []
        for (var end = d.length; end > 0 && out.length < 13; end -= 7) {
            var s = 0, m = 0
            for (var i = Math.max(0, end - 7); i < end; i++) { s += d[i][0]; m += d[i][1] }
            out.unshift([s, m])
        }
        return out
    }
    function total(at, days) { return (g.days || []).slice(-days).reduce(function (a, x) { return a + x[at] }, 0) }

    GrowthWidget { width: parent.width; height: 300 }
    Muted {
        width: parent.width; wrapMode: Text.Wrap; size: 12
        text: "Each finished step is 10 points and each hour of real study is 10. A week is compared with your own last four." +
            (gr.g.rewards ? " " + (gr.g.tiers || []).map(function (t) { return t.name + " at " + t.need }).join(", ") + " points pay coins, once a week." : "")
    }
    Repeater {
        model: [["Steps finished, by week", 0, 1, "", "steps"], ["Hours of study, by week", 1, 60, " h", "minutes"]]
        Card {
            id: chart
            readonly property int at: modelData[1]
            readonly property real by: modelData[2]
            readonly property string unit: modelData[3]
            readonly property real peak: gr.weeks.reduce(function (a, w) { return Math.max(a, w[chart.at]) }, 1)
            width: gr.width; height: 170
            Label { x: 18; y: 12; text: modelData[0]; size: 14; font.weight: Font.DemiBold }
            Muted { anchors.right: parent.right; anchors.rightMargin: 18; y: 14; size: 11
                text: "Last 30 days: " + Math.round(gr.total(chart.at, 30) / chart.by) + chart.unit + "" }
            Row {
                id: bars
                x: 18; y: 40; height: 108; spacing: 6
                Repeater {
                    model: gr.weeks
                    Item {
                        width: (chart.width - 36 - 72) / 13; height: bars.height
                        readonly property real v: modelData[chart.at]
                        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: Math.max(4, parent.v / chart.peak * 88); radius: Math.min(8, width / 2); color: index === gr.weeks.length - 1 ? Theme.accent : Theme.tonal }
                        Muted { anchors.bottom: parent.bottom; anchors.bottomMargin: Math.max(4, parent.v / chart.peak * 88) + 3; width: parent.width; horizontalAlignment: Text.AlignHCenter; size: 9
                            text: parent.v ? (Math.round(parent.v / chart.by * 10) / 10) + "" : "" }
                    }
                }
            }
            Muted { x: 18; y: 150; size: 9; text: "13 weeks ago" }
            Muted { anchors.right: parent.right; anchors.rightMargin: 18; y: 150; size: 9; text: "This week" }
        }
    }
}
