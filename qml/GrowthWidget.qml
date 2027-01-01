// Growth this week against last week, as the Feather app shows it. A higher curve earns more.
import QtQuick
import "."

Card {
    id: gw
    readonly property var g: (S.journey || {}).growth || ({week: [], last: [], tiers: [], base: 60, first: true})
    readonly property int now: g.week.length ? g.week[g.week.length - 1] : 0
    readonly property int then: g.last.length >= g.week.length && g.week.length ? g.last[g.week.length - 1] : 0
    readonly property var next: g.rewards ? g.tiers.filter(function (t) { return !t.got })[0] || null : null
    Tap { anchors.fill: parent; ringRadius: 26; Accessible.name: "Your growth"; onClicked: sh.open("rewards", "growth") }
    Label { x: 18; y: 14; text: "Your growth"; size: 15; font.weight: Font.DemiBold }
    Muted {
        x: 18; y: 36; width: parent.width - 180; size: 12; elide: Text.ElideRight; wrapMode: Text.NoWrap
        text: gw.g.first ? "Finish steps and study: your curve starts here."
            : gw.next ? Math.max(0, gw.next.need - gw.now) + " more points to reach " + gw.next.name
            : gw.now >= gw.then ? "Ahead of last week by " + (gw.now - gw.then) : "Last week was " + gw.then + " by now"
    }
    Column {
        anchors.right: parent.right; anchors.rightMargin: 18; y: 12
        Label { anchors.right: parent.right; text: gw.now; size: 24; font.weight: Font.Bold; color: Theme.accent }
        Muted { anchors.right: parent.right; text: "points this week"; size: 10 }
    }
    Row {
        x: 18; y: 56; spacing: 14
        Repeater {
            model: [["This week", Theme.accent], ["Last week", Theme.text3]]
            Row {
                spacing: 5
                Rectangle { width: 14; height: 4; radius: 2; anchors.verticalCenter: parent.verticalCenter; color: modelData[1] }
                Muted { text: modelData[0]; size: 10 }
            }
        }
    }
    GrowthChart { x: 8; y: 76; width: parent.width - 16; height: parent.height - 84 }
}
