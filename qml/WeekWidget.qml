// Widget: the days in a row.
import QtQuick
import "."

Card {
    id: week
    height: 112
    readonly property int today: (new Date(M.now * 1000).getDay() + 6) % 7
    readonly property int last: S.streak_today ? today : today - 1     // the streak's newest day
    Label { x: 16; y: 14; text: S.streak + (S.streak === 1 ? " day" : " days") + " in a row"; size: 14; font.weight: Font.Medium }
    Muted { anchors.right: parent.right; anchors.rightMargin: 16; y: 16; text: "This week"; size: 12; wrapMode: Text.NoWrap }
    Row {
        x: 16; y: 46
        Repeater {
            model: ["M", "T", "W", "T", "F", "S", "S"]
            Column {
                width: (week.width - 32) / 7
                spacing: 4
                readonly property bool hit: index <= week.last && week.last - index < S.streak
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 30; height: 30; radius: hit ? 10 : 15
                    color: hit ? Theme.accent : Theme.s3
                    border.width: index === week.today ? 2 : 0; border.color: Theme.streak
                    Gl { visible: parent.parent.hit; anchors.centerIn: parent; size: 14; name: "feather"; color: Theme.accentText }
                }
                Muted { anchors.horizontalCenter: parent.horizontalCenter; text: modelData; size: 11 }
            }
        }
    }
}
