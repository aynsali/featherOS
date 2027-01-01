// Coins collected: each flies from the button that was pressed to where its kind is counted, which then counts up.
import QtQuick
import "."

Item {
    id: burst
    anchors.fill: parent
    z: 60
    property point a
    property var ends: []           // where gold, silver and bronze are counted
    readonly property point b: ends.length ? ends[0] : a
    property var flock: []
    property int won: 0

    // press `from` to collect; `totals` is the row's Repeater of gold, silver and bronze, or nothing when
    // this screen shows no totals: then the coins rise from the button
    function claim(from, totals) {
        var start = at(from), ends = targets(start, totals)
        Theme.claim(function (got) { burst.fly(start, ends, got) })
    }
    function send(from, totals, got) { var start = at(from); fly(start, targets(start, totals), got) }   // already paid
    function at(from) { return burst.mapFromItem(from, from.width / 2, from.height / 2) }
    function targets(start, totals) {
        var ends = []
        for (var i = 0; i < 3; i++) {
            var to = totals ? totals.itemAt(i) || totals.itemAt(0) : null
            ends.push(to ? burst.mapFromItem(to, Math.min(16, to.width / 2), Math.min(16, to.height / 2)) : Qt.point(start.x, Math.max(40, start.y - 170)))
        }
        return ends
    }
    function fly(start, where, got) {
        var list = [], total = 0
        var kinds = ["g", "s", "b"]
        for (var i = 0; i < kinds.length; i++) {
            var n = got && got[kinds[i]] ? got[kinds[i]] : 0
            total += n
            for (var k = 0; k < Math.min(n, 5); k++) list.push(kinds[i])
        }
        if (!total) return
        a = start; ends = where; won = total
        flock = Reward.calm ? [] : list
        said.restart()
        clear.restart()
    }
    Timer { id: clear; interval: 2200; onTriggered: burst.flock = [] }

    Repeater {
        model: burst.flock
        Coin {
            id: c
            kind: modelData
            size: 28
            property real t: 0
            readonly property point to: burst.ends[["g", "s", "b"].indexOf(modelData)]
            readonly property real fan: (index % 2 ? 1 : -1) * (24 + (index * 17) % 46)
            x: burst.a.x + (to.x - burst.a.x) * t + fan * Math.sin(Math.PI * t) - size / 2
            y: burst.a.y + (to.y - burst.a.y) * t - 60 * Math.sin(Math.PI * t) - size / 2
            visible: t > 0 && t < 1
            SequentialAnimation on t {
                PauseAnimation { duration: index * 55 }
                NumberAnimation { from: 0.001; to: 1; duration: 620; easing.type: Easing.InOutCubic }
            }
        }
    }
    Label {
        id: plus
        text: "+" + burst.won
        size: 24
        font.weight: Font.Bold
        color: Reward.coin.onTint
        opacity: 0
        x: Math.round(burst.b.x - width / 2)
        property real rise: 0
        y: Math.round(burst.b.y - 40 - rise)
        style: Text.Outline
        styleColor: "#000000"
        ParallelAnimation {
            id: said
            NumberAnimation { target: plus; property: "rise"; from: 0; to: 30; duration: 1700; easing.type: Easing.OutCubic }
            SequentialAnimation {
                NumberAnimation { target: plus; property: "opacity"; from: 0; to: 1; duration: 150 }
                PauseAnimation { duration: 1200 }
                NumberAnimation { target: plus; property: "opacity"; to: 0; duration: 350 }
            }
        }
    }
}
