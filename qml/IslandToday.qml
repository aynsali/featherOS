// Today: the time left, the month, and what comes next.
import QtQuick
import "."

Item {
    id: today
    implicitHeight: 200
    readonly property int remaining: Math.max(0, S.limit - S.used)
    readonly property var date: new Date(M.now * 1000)
    readonly property string monthKey: date.getFullYear() + "-" + date.getMonth() + "-" + date.getDate()
    readonly property var days: {
        var p = monthKey.split("-").map(Number)
        var first = new Date(p[0], p[1], 1), lead = (first.getDay() + 6) % 7, len = new Date(p[0], p[1] + 1, 0).getDate()
        var out = [], cells = Math.ceil((lead + len) / 7) * 7
        for (var i = 0; i < cells; i++) {
            var d = new Date(p[0], p[1], i - lead + 1)
            out.push({n: d.getDate(), here: d.getMonth() === p[1], now: d.getMonth() === p[1] && d.getDate() === p[2]})
        }
        return out
    }
    readonly property var coming: {
        var out = [], l = S.lessons || []
        for (var i = 0; i < l.length && out.length < (S.settings && S.settings.bed_enabled ? 2 : 3); i++)
            if (!l[i].done && !l[i].locked) out.push({icon: "book", title: l[i].title, sub: l[i].subject || l[i].track, id: l[i].id})
        if (S.settings && S.settings.bed_enabled) out.push({icon: "moon", title: "Bedtime", sub: "Locks at " + S.settings.bed_on, id: ""})
        return out
    }
    signal open(string id)

    Box {
        width: 170; height: parent.height
        title: "Screen time"
        Column {
            y: 8
            Label {
                text: today.remaining >= 3600 ? Math.floor(today.remaining / 3600) + " h " + Math.floor(today.remaining % 3600 / 60) + " m" : Math.floor(today.remaining / 60) + " min"
                size: 32; tight: -0.035; font.weight: Font.DemiBold
            }
            Muted { text: "left today"; size: 12.5 }
        }
        Column {
            anchors.bottom: parent.bottom
            width: parent.width
            spacing: 8
            Bar { width: parent.width; value: S.used / Math.max(1, S.limit) }
            Muted { text: Theme.hm(S.used) + " used"; size: 11.5 }
        }
    }
    Box {
        x: 180; width: parent.width - 390; height: parent.height
        Grid {
            anchors.horizontalCenter: parent.horizontalCenter
            y: -2
            columns: 7
            readonly property real cell: parent.width / 7
            Repeater {
                model: ["Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"]
                Label { width: parent.cell; height: 22; horizontalAlignment: Text.AlignHCenter; text: modelData; size: 11; color: Theme.text3 }
            }
            Repeater {
                model: today.days
                Item {
                    width: parent.cell; height: today.days.length > 35 ? 25 : 30
                    Rectangle { anchors.centerIn: parent; width: 30; height: 22; radius: 11; color: Theme.accent; visible: modelData.now }
                    Label { anchors.centerIn: parent; text: modelData.n; size: 12; font.weight: modelData.now ? Font.Bold : Font.Normal; color: modelData.now ? Theme.accentText : modelData.here ? Theme.text : Theme.text3; opacity: modelData.here ? 1 : 0.6 }
                }
            }
        }
    }
    Box {
        x: parent.width - 200; width: 200; height: parent.height
        title: "Coming up"
        Column {
            width: parent.width
            spacing: 4
            Repeater {
                model: today.coming
                Tap {
                    width: parent.width; height: 44; ringRadius: 12
                    enabled: !!modelData.id
                    onClicked: today.open(modelData.id)
                    Rectangle { anchors.fill: parent; anchors.leftMargin: -6; anchors.rightMargin: -6; radius: 12; color: parent.hovered && parent.enabled ? Theme.line : "transparent" }
                    Rectangle { y: 6; width: 32; height: 32; radius: 11; color: Theme.s2; Gl { anchors.centerIn: parent; size: 15; name: modelData.icon } }
                    Column {
                        x: 42; width: parent.width - 42; anchors.verticalCenter: parent.verticalCenter
                        Label { width: parent.width; text: modelData.title; size: 13; font.weight: Font.DemiBold; elide: Text.ElideRight }
                        Muted { width: parent.width; text: modelData.sub; size: 11.5; elide: Text.ElideRight; wrapMode: Text.NoWrap }
                    }
                }
            }
            Muted { visible: today.coming.length === 0; text: "Nothing waiting." }
        }
    }
}
