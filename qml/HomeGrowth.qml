// This week against last week: one number and its line.
import QtQuick
import "."

HomePiece {
    id: hg
    readonly property var g: (S.journey || {}).growth || ({week: [], last: []})
    readonly property int now: g.week.length ? g.week[g.week.length - 1] : 0
    readonly property bool fresh: !now && !g.last.length      // nothing to draw yet
    readonly property int then: g.last.length ? g.last[Math.max(0, g.week.length - 1)] || 0 : 0
    says: "Your growth: " + now + " points this week"
    onClicked: sh.open("rewards", "growth")
    Column {
        id: words
        x: Math.round(24 * hg.u); anchors.verticalCenter: parent.verticalCenter; spacing: 0
        Label { text: hg.fresh ? "Your first week" : hg.now + " points"; size: 19 * hg.u; font.weight: Font.Bold; color: Theme.wText }
        Label { text: hg.fresh ? "Each lesson lifts your line here" : !hg.g.last.length || !hg.then ? "this week" : hg.now > hg.then ? hg.now - hg.then + " more than last week" : hg.now === hg.then ? "the same as last week" : hg.then - hg.now + " less than last week"; size: 13 * hg.u; color: Theme.wText2 }
    }
    HomeCurve { u: hg.u; visible: !hg.fresh; x: words.x + words.width + Math.round(20 * hg.u); width: parent.width - x - Math.round(24 * hg.u); y: Math.round(18 * hg.u); height: parent.height - 2 * y }
}
