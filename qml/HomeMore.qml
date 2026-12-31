// The rest of the home screen, below the first view: every app, screen time, and how the study is going.
import QtQuick
import QtQuick.Layouts
import "."

Column {
    id: more
    spacing: 14
    property var installed: []
    function refresh() { installed = sh.appList() }
    Component.onCompleted: refresh()

    readonly property var all: Object.keys(Theme.apps).map(function (k) { return {id: k, name: Theme.apps[k][0]} }).concat(installed)

    // ---------- apps ----------
    Card {
        glass: true
        width: more.width
        height: grid.y + grid.height + 20
        Label { x: 20; y: 16; text: "Apps"; size: 16; font.weight: Font.DemiBold }
        Flow {
            id: grid
            x: 20; y: 48
            width: parent.width - 40
            spacing: 8
            readonly property int cols: Math.max(1, Math.floor((width + spacing) / 108))
            readonly property real cell: Math.floor((width - (cols - 1) * spacing) / cols)
            Repeater {
                model: more.all
                Tap {
                    width: grid.cell; height: 96; ringRadius: 18
                    onClicked: modelData.desktop ? sh.launch(modelData.id) : sh.open(modelData.id)
                    Rectangle { anchors.fill: parent; radius: 18; color: Theme.s2; opacity: parent.hovered ? 1 : 0; Behavior on opacity { NumberAnimation { duration: 150 } } }
                    Art { y: 12; anchors.horizontalCenter: parent.horizontalCenter; size: 46; source: Theme.img("app", modelData.desktop ? "program" : modelData.id) }
                    Label { x: 6; y: 68; width: parent.width - 12; horizontalAlignment: Text.AlignHCenter; text: modelData.name; size: 13; elide: Text.ElideRight }
                }
            }
        }
    }

    Item {
        width: more.width
        height: Math.max(time.height, study.height)

        // ---------- screen time ----------
        Card {
            id: time
            glass: true
            width: Math.round((more.width - 14) * 0.56)
            height: Math.max(usage.height + 40, study.wanted)
            // The rules service reports every two seconds. Everything here moves in whole minutes, so the
            // screen is only drawn again when something shown has really changed.
            readonly property int used: Math.floor(S.used / 60) * 60
            readonly property string appsText: {
                var m = S.apps || {}
                return JSON.stringify(Object.keys(m).map(function (k) { return {name: k, secs: Math.floor(m[k] / 60) * 60} }).sort(function (a, b) { return b.secs - a.secs || a.name.localeCompare(b.name) }).slice(0, 6))
            }
            readonly property var apps: JSON.parse(appsText)
            readonly property string weekText: {
                var out = []
                for (var i = 6; i >= 0; i--) {
                    var d = new Date((M.now - i * 86400) * 1000)
                    var key = Qt.formatDate(d, "yyyy-MM-dd")
                    out.push({day: Theme.date(M.now - i * 86400, "ddd"), secs: i === 0 ? used : S.days && S.days[key] ? S.days[key].used : 0})
                }
                return JSON.stringify(out)
            }
            readonly property var week: JSON.parse(weekText)
            readonly property real peak: week.reduce(function (m, d) { return Math.max(m, d.secs) }, 1800)
            Column {
                id: usage
                x: 20; y: 16
                width: parent.width - 40
                spacing: 10
                RowLayout {
                    width: parent.width
                    Label { Layout.fillWidth: true; text: "Screen time"; size: 16; font.weight: Font.DemiBold }
                    Muted { text: Theme.hm(time.used) + " of " + Theme.hm(S.limit); wrapMode: Text.NoWrap }
                    Cta { small: true; ghost: true; label: "Open"; onClicked: sh.open("screentime") }
                }
                Bar { width: parent.width; value: time.used / Math.max(1, S.limit); slide: 0 }
                Muted { width: parent.width; text: Theme.hm(S.limit - time.used) + " left today" + (S.settings && S.settings.bed_enabled ? " · bedtime " + S.settings.bed_on : "") }
                Label { text: "Apps today"; size: 14; font.weight: Font.DemiBold; topPadding: 4 }
                Muted { visible: time.apps.length === 0; text: "Nothing yet." }
                Repeater {
                    model: time.apps
                    Item {
                        width: usage.width; height: 20
                        Label { width: 96; anchors.verticalCenter: parent.verticalCenter; text: modelData.name; size: 13; elide: Text.ElideRight }
                        Bar { x: 104; width: parent.width - 180; anchors.verticalCenter: parent.verticalCenter; value: modelData.secs / Math.max(1, time.apps[0].secs); slide: 0 }
                        Muted { anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; text: Theme.hm(modelData.secs); size: 12; wrapMode: Text.NoWrap }
                    }
                }
                Label { text: "Last 7 days"; size: 14; font.weight: Font.DemiBold; topPadding: 4 }
                Row {
                    spacing: 6
                    Repeater {
                        model: time.week
                        Column {
                            width: (usage.width - 36) / 7
                            spacing: 4
                            Item {
                                width: parent.width; height: 62
                                Rectangle { anchors.bottom: parent.bottom; anchors.horizontalCenter: parent.horizontalCenter; width: Math.min(28, parent.width); height: Math.max(4, parent.height * modelData.secs / time.peak); radius: 6; color: index === 6 ? Theme.accent : Theme.tint(Theme.accent, 0.35) }
                            }
                            Muted { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.day; size: 11 }
                        }
                    }
                }
            }
        }

        // ---------- study ----------
        Card {
            id: study
            glass: true
            x: time.width + 14
            width: more.width - x
            readonly property real wanted: work.height + 40
            height: time.height
            Column {
                id: work
                x: 20; y: 16
                width: parent.width - 40
                spacing: 10
                RowLayout {
                    width: parent.width
                    Label { Layout.fillWidth: true; text: "Your study"; size: 16; font.weight: Font.DemiBold }
                    Cta { small: true; ghost: true; label: "All lessons"; onClicked: sh.open("learn") }
                }
                Repeater {
                    model: Theme.tracks()
                    Column {
                        width: work.width
                        spacing: 5
                        readonly property var rows: (S.lessons || []).filter(function (l) { return l.track === modelData.track })
                        readonly property int done: rows.filter(function (l) { return l.done }).length
                        RowLayout {
                            width: parent.width
                            Label { Layout.fillWidth: true; text: modelData.name; size: 13; elide: Text.ElideRight }
                            Muted { text: done + " of " + rows.length; size: 12; wrapMode: Text.NoWrap }
                        }
                        Bar { width: parent.width; value: done / Math.max(1, rows.length) }
                    }
                }
                Muted {
                    readonly property var videos: (S.lessons || []).filter(function (l) { return !!l.video })
                    visible: videos.length > 0
                    width: parent.width
                    topPadding: 4
                    text: "Classes watched: " + videos.filter(function (l) { return l.class_done }).length + " of " + videos.length
                }
                Repeater {
                    model: (S.exams || []).slice(0, 4)
                    ListItem {
                        width: work.width
                        icon: "target"; title: modelData.title
                        sub: modelData.best < 0 ? "Exam · " + modelData.total + " questions" : "Exam · " + modelData.best + " of " + modelData.total
                        onClicked: sh.open("learn", "exam:" + modelData.id)
                    }
                }
            }
        }
    }
}
