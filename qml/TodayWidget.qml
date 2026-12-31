// Widget: screen time left, and today's three rings.
import QtQuick
import "."

Card {
    id: t
    height: body.height + 32
    readonly property int used: Math.floor(S.used / 60) * 60
    readonly property int remain: Math.max(0, S.limit - used)
    readonly property var rings: [[Theme.accent, S.today_xp >= S.goal_xp ? "" + S.today_xp : S.today_xp + "/" + S.goal_xp, "XP", S.today_xp / Math.max(1, S.goal_xp)],
        [Theme.lesson, Math.min(1, S.today_lessons) + "/1", "Lesson", S.today_lessons], [Theme.streak, (S.read ? 1 : 0) + "/1", "Reading", S.read ? 1 : 0]]
    Tap { anchors.fill: parent; ringRadius: 20; onClicked: sh.open("screentime") }
    Column {
        id: body
        x: 16; y: 16; width: parent.width - 32
        spacing: 6
        Label { text: "Screen time left"; size: 12; font.weight: Font.Medium; color: Theme.accent }
        Label { text: Theme.hm(t.remain); size: 32; font.weight: Font.Medium }
        Bar { width: parent.width; value: t.used / Math.max(1, S.limit); slide: 0 }   // no animation: it would redraw the whole screen each minute
        Muted { width: parent.width; size: 11; elide: Text.ElideRight; wrapMode: Text.NoWrap; text: Theme.hm(t.used) + " used" + (S.settings && S.settings.bed_enabled ? " · bedtime " + S.settings.bed_on : "") }
        Item { width: 1; height: 6 }
        Row {
            width: parent.width
            Repeater {
                model: 3
                Column {
                    width: body.width / 3
                    spacing: 4
                    Item {
                        width: 64; height: 64; anchors.horizontalCenter: parent.horizontalCenter
                        Ring { width: 64; height: 64; radius_: 27; thick: 8; colour: t.rings[index][0]; value: t.rings[index][3] }
                        Label { anchors.centerIn: parent; text: t.rings[index][1]; size: 11; font.weight: Font.Bold }
                    }
                    Muted { anchors.horizontalCenter: parent.horizontalCenter; text: t.rings[index][2]; size: 11 }
                }
            }
        }
    }
}
