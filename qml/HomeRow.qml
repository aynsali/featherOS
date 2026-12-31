// The second row: screen time, what is playing, and the week.
import QtQuick
import "."

Item {
    id: row
    implicitHeight: 148
    readonly property real unit: (width - 28) / (1.1 + 1.12 + 0.96)
    property string song: ""
    Component.onCompleted: { var s = sh.songs(); song = s.length ? s[0] : "" }

    // ---------- screen time ----------
    Card {
        id: time
        glass: true
        width: Math.round(row.unit * 1.1); height: parent.height
        readonly property int used: Math.floor(S.used / 60) * 60
        readonly property int remain: Math.max(0, S.limit - used)
        readonly property var colours: ["#4f8dff", "#9a6bff", "#22c2a0", "#ff6b98"]
        readonly property string partsText: {
            var m = S.apps || {}
            return JSON.stringify(Object.keys(m).map(function (k) { return {name: k, secs: Math.floor(m[k] / 60) * 60} }).filter(function (a) { return a.secs >= 60 }).sort(function (a, b) { return b.secs - a.secs || a.name.localeCompare(b.name) }).slice(0, 4))
        }
        readonly property var parts: JSON.parse(partsText)
        Tap { anchors.fill: parent; ringRadius: 26; onClicked: sh.open("screentime") }
        Label { x: 20; y: 16; text: "Screen time"; size: 16; font.weight: Font.DemiBold }
        Muted { anchors.right: parent.right; anchors.rightMargin: 20; y: 18; text: S.settings && S.settings.bed_enabled ? "Bedtime " + S.settings.bed_on : "Today"; size: 13 }
        Row {
            x: 20; y: 50
            spacing: 6
            Label { id: big; text: time.remain >= 3600 ? Math.floor(time.remain / 3600) + " h " + Math.floor(time.remain % 3600 / 60) + " m" : Math.floor(time.remain / 60) + " min"; size: 30; tight: -0.035; font.weight: Font.DemiBold }
            Muted { anchors.baseline: big.baseline; text: "left of " + (S.limit % 3600 ? Theme.hm(S.limit) : S.limit / 3600 + " h"); size: 13 }
        }
        Rectangle {
            x: 20; y: 98; width: parent.width - 40; height: 12; radius: 6; color: Theme.line
            Row {
                spacing: 3
                Repeater {
                    model: time.parts
                    Rectangle { width: Math.max(6, (time.width - 40) * modelData.secs / Math.max(1, S.limit, time.used)); height: 12; radius: 3; color: time.colours[index] }
                }
            }
        }
        Row {
            x: 20; y: 118; width: parent.width - 30
            spacing: 14
            clip: true
            Repeater {
                model: time.parts
                Row {
                    spacing: 6
                    Rectangle { anchors.verticalCenter: parent.verticalCenter; width: 8; height: 8; radius: 4; color: time.colours[index] }
                    Muted { text: modelData.name + " " + (modelData.secs >= 3600 ? Math.floor(modelData.secs / 3600) + "h " : "") + Math.floor(modelData.secs % 3600 / 60) + "m"; size: 12; wrapMode: Text.NoWrap }
                }
            }
            Muted { visible: time.parts.length === 0; text: "Nothing counted yet today."; size: 12; wrapMode: Text.NoWrap }
        }
    }

    // ---------- now playing ----------
    Card {
        id: playing
        glass: true
        x: time.width + 14; width: Math.round(row.unit * 1.12); height: parent.height
        Label { x: 20; y: 16; text: "Now playing"; size: 16; font.weight: Font.DemiBold }
        Tap {
            anchors.right: parent.right; anchors.rightMargin: 14; y: 12; width: songsWord.implicitWidth + 16; height: 26; ringRadius: 13
            onClicked: sh.island("music")
            Muted { id: songsWord; anchors.centerIn: parent; text: "All songs"; size: 13; wrapMode: Text.NoWrap }
        }
        Rectangle {
            x: 20; y: 70; width: 52; height: 52; radius: 13
            gradient: Gradient { GradientStop { position: 0; color: "#ff9a5a" } GradientStop { position: 1; color: "#d9407a" } }
            Gl { anchors.centerIn: parent; size: 22; name: "music"; color: "#ffffff" }
        }
        Column {
            x: 84; y: 76; width: parent.width - x - controls.width - 22
            Label { width: parent.width; text: M.track || row.song || "No songs yet"; size: 15; font.weight: Font.DemiBold; elide: Text.ElideRight }
            Muted { width: parent.width; text: M.track ? (M.paused ? "Paused" : "Your music") : row.song ? "Press play" : "Add some to Music"; size: 13; elide: Text.ElideRight; wrapMode: Text.NoWrap }
        }
        Row {
            id: controls
            anchors.right: parent.right; anchors.rightMargin: 14; y: 72
            Tap { width: 34; height: 48; ringRadius: 17; onClicked: sh.musicStep(-1); Gl { anchors.centerIn: parent; size: 15; name: "prev" } }
            Tap {
                width: 48; height: 48; ringRadius: 24; onClicked: sh.musicToggle()
                Rectangle { anchors.fill: parent; radius: 24; color: Theme.text }
                Gl { anchors.centerIn: parent; size: 18; name: M.track && !M.paused ? "pause" : "play"; color: Theme.frame }
            }
            Tap { width: 34; height: 48; ringRadius: 17; onClicked: sh.musicStep(1); Gl { anchors.centerIn: parent; size: 15; name: "next" } }
        }
    }

    // ---------- this week ----------
    Card {
        id: week
        glass: true
        x: playing.x + playing.width + 14; width: parent.width - x; height: parent.height
        readonly property int today: (new Date(M.now * 1000).getDay() + 6) % 7
        readonly property int last: S.today_xp > 0 ? today : today - 1     // the streak's newest day
        Label { x: 20; y: 16; text: "This week"; size: 16; font.weight: Font.DemiBold }
        Muted { anchors.right: parent.right; anchors.rightMargin: 20; y: 18; text: S.streak + (S.streak === 1 ? " day" : " days") + " in a row"; size: 13 }
        Row {
            id: days
            x: 20; y: 56
            readonly property real pill: Math.min(32, (week.width - 40 - 6 * 6) / 7)
            spacing: (week.width - 40 - 7 * pill) / 6
            Repeater {
                model: ["Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"]
                Column {
                    spacing: 6
                    readonly property bool hit: index <= week.last && week.last - index < S.streak
                    readonly property bool now: index === week.today
                    Item {
                        width: days.pill; height: 46
                        Rectangle { visible: now; anchors.fill: parent; anchors.margins: -4; radius: width / 2; color: "transparent"; border.width: 2; border.color: Theme.streak; antialiasing: true }
                        Rectangle {
                            anchors.fill: parent; radius: width / 2; antialiasing: true
                            color: Theme.line
                            gradient: hit ? lit : null
                            Gradient { id: lit; GradientStop { position: 0; color: "#ffd27a" } GradientStop { position: 1; color: "#ff7a45" } }
                        }
                        Gl { visible: hit; anchors.centerIn: parent; size: 17; name: "feather"; color: "#3a1300" }
                    }
                    Label { anchors.horizontalCenter: parent.horizontalCenter; text: modelData; size: 11; color: now ? Theme.text : Theme.text3 }
                }
            }
        }
    }
}
