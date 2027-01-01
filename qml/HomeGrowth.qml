// This week against last week, and the season as one thin line.
import QtQuick
import "."

HomePiece {
    id: hg
    readonly property var g: (S.journey || {}).growth || ({week: [], last: [], tiers: [], base: 60, first: true})
    readonly property var season: (S.journey || {}).season || ({n: 1, percent: 0, days_left: 0, warn: false})
    readonly property int now: g.week.length ? g.week[g.week.length - 1] : 0
    says: "Your growth: " + now + " points this week. Season " + season.n + " is at " + season.percent + " percent"
    onClicked: sh.open("rewards", "growth")
    Label { x: 24; y: 18; text: "This week"; size: 14; color: Reward.surface.text2 }
    Label { x: 24; y: 36; text: hg.now; size: Reward.text.bigNumber; font.weight: Font.Bold; color: Reward.surface.text }
    Label { x: 24; y: 88; text: "points"; size: 13; color: Reward.surface.text2 }
    GrowthChart { x: 140; y: 16; width: parent.width - 156; height: parent.height - 76; simple: true; ink: Reward.xp.bar; faint: Theme.tint(Reward.surface.text2, 0.55); grid: Reward.surface.line }
    Label { x: 24; y: parent.height - 34; text: "Season " + hg.season.n; size: 12; font.weight: Font.DemiBold; color: Reward.surface.text }
    RewardBar { x: 100; y: parent.height - 29; width: parent.width - 224; meaning: "season"; thick: Reward.progress.barSmall; value: hg.season.percent / 100; track: Reward.surface.raised }
    Label { anchors.right: parent.right; anchors.rightMargin: 24; y: parent.height - 34; size: 12; text: hg.season.days_left + (hg.season.days_left === 1 ? " day left" : " days left"); color: hg.season.warn ? Reward.quest.bar : Reward.surface.text2 }
}
