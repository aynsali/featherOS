// The Calendar: a month with each day's Hijri date, and one day in full with its prayer times and what is on it.
import QtQuick
import FeatherUI 1.0

Item {
    id: page
    property var host: null
    readonly property string today: S.day || ""
    property string month: ""          // "2027-01"
    property string chosen: ""
    property var view: ({days: [], first_weekday: 0, day: {prayers: [], events: [], habits: [], hijri: {}}})
    readonly property var sal: S.salah || ({})
    property bool canAdd: false      // a day from today on with nothing on it
    readonly property var kinds: ({task: ["To-do", Reward.xp.bar], goal: ["Goal", Reward.coin.bar], test: ["Test", Reward.done.bar], season: ["Season", Reward.season.bar]})

    function load() {
        if (!month) return
        var m = month
        Theme.act("calendar", {month: m, date: chosen}, function (got) {
            if (got.month !== page.month) return
            page.view = got
            page.chosen = got.day.date
            page.canAdd = !got.day.events.length && got.day.date >= page.today
        })
    }
    function go(step) {
        var d = new Date(month + "-15T12:00:00")
        d.setMonth(d.getMonth() + step)
        month = Qt.formatDate(d, "yyyy-MM")
        chosen = month === today.slice(0, 7) ? today : month + "-01"
        load()
    }
    function pick(date) { chosen = date; load() }
    onTodayChanged: if (!month && today) { month = today.slice(0, 7); chosen = today; load() }
    Component.onCompleted: if (today) { month = today.slice(0, 7); chosen = today; load() }
    Connections { target: S; function onYawmiChanged() { page.load() } }

    readonly property var hijriSpan: {
        var names = []
        ;(view.days || []).forEach(function (d) { var n = d.hijri_name + " " + d.hijri_year; if (names.indexOf(n) < 0) names.push(n) })
        return names.join("  ·  ")
    }

    Rectangle {
        id: grid
        x: 8; anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.bottomMargin: 8
        width: parent.width - info.width - 24
        radius: 24; color: Theme.s2
        Label { id: name; x: 20; y: 14; text: page.month ? new Date(page.month + "-15T12:00:00").toLocaleDateString(Qt.locale("en_GB"), "MMMM yyyy") : ""; size: 22; font.weight: Font.Bold }
        Label { x: 20; y: 44; text: page.hijriSpan; size: 12; color: Theme.text2 }
        Row {
            anchors.right: parent.right; anchors.rightMargin: 14; y: 18; spacing: 4
            Cta { small: true; ghost: true; label: "Today"; onClicked: { page.month = page.today.slice(0, 7); page.pick(page.today) } }
            IconBtn { size: 34; icon: "chevl"; name: "The month before"; onClicked: page.go(-1) }
            IconBtn { size: 34; icon: "chevr"; name: "The month after"; onClicked: page.go(1) }
        }
        Item {
            id: days
            x: 12; y: 72; width: parent.width - 24; height: parent.height - y - 12
            readonly property real cw: width / 7
            readonly property real ch: (height - 22) / 6
            Repeater {
                model: ["Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"]
                Label { required property int index; required property string modelData; x: index * days.cw; width: days.cw; horizontalAlignment: Text.AlignHCenter; text: modelData; size: 12; color: index === 4 ? Theme.accent : Theme.text3 }
            }
            Repeater {
                model: page.view.days
                Tap {
                    id: cell
                    required property var modelData
                    required property int index
                    readonly property int at: page.view.first_weekday + index
                    readonly property bool now: modelData.date === page.today
                    readonly property bool on: modelData.date === page.chosen
                    x: (at % 7) * days.cw + 2; y: 22 + Math.floor(at / 7) * days.ch + 2
                    width: days.cw - 4; height: days.ch - 4
                    ringRadius: 16
                    Accessible.name: modelData.date
                    onClicked: page.pick(modelData.date)
                    Rectangle { anchors.fill: parent; radius: 16; color: cell.now ? Theme.accent : cell.on ? Theme.sel : cell.hovered ? Theme.s3 : Theme.inset }
                    Label { x: 10; y: 6; text: cell.modelData.d; size: 17; font.weight: Font.Bold; color: cell.now ? Theme.accentText : Theme.text }
                    Label { anchors.right: parent.right; anchors.rightMargin: 8; y: 9; text: cell.modelData.hijri; size: 11; color: cell.now ? Theme.accentText : Theme.text2 }
                    Row {
                        x: 10; anchors.bottom: parent.bottom; anchors.bottomMargin: 8; spacing: 4
                        Repeater {
                            model: cell.modelData.marks
                            Rectangle { required property string modelData; width: 7; height: 7; radius: 3.5; color: cell.now ? Theme.accentText : (page.kinds[modelData] || ["", Theme.text2])[1] }
                        }
                    }
                }
            }
        }
    }

    Rectangle {
        id: info
        anchors.right: parent.right; anchors.rightMargin: 8; anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.bottomMargin: 8
        width: Math.max(260, Math.min(320, page.width * 0.3))
        radius: 24; color: Theme.s2
        Scroll {
            anchors.fill: parent; anchors.margins: 14
            spacing: 8
            Label { width: parent.width; wrapMode: Text.Wrap; size: 18; font.weight: Font.Bold; text: page.chosen ? new Date(page.chosen + "T12:00:00").toLocaleDateString(Qt.locale("en_GB"), "dddd d MMMM") : "" }
            Label { text: page.view.day.hijri.day ? page.view.day.hijri.day + " " + page.view.day.hijri.name + " " + page.view.day.hijri.year : ""; size: 13; color: Theme.text2 }
            Label { topPadding: 6; text: "On this day"; size: 13; font.weight: Font.Medium; color: Theme.accent }
            Repeater {
                model: page.view.day.events
                Rectangle {
                    required property var modelData
                    width: parent.width; height: 48; radius: 16; color: Theme.s3
                    Rectangle { x: 12; anchors.verticalCenter: parent.verticalCenter; width: 5; height: 28; radius: 2.5; color: (page.kinds[parent.modelData.kind] || ["", Theme.accent])[1] }
                    Label { x: 28; y: 6; width: parent.width - 38; elide: Text.ElideRight; text: parent.modelData.title; size: 14; font.weight: Font.DemiBold }
                    Label { x: 28; y: 27; text: (page.kinds[parent.modelData.kind] || ["", ""])[0] + (parent.modelData.done ? "  ·  done" : ""); size: 11; color: Theme.text2 }
                }
            }
            Empty {
                visible: !(page.view.day.events || []).length
                width: parent.width; compact: true
                picture: "events"; title: "Nothing on this day"
            }
            Cta { visible: page.canAdd; x: (parent.width - width) / 2; small: true; label: "Add a to-do"; onClicked: sh.open("yawmi", "add:" + page.chosen) }
            Label { visible: (page.view.day.habits || []).length > 0; topPadding: 6; text: "Habits"; size: 13; font.weight: Font.Medium; color: Theme.accent }
            Repeater {
                model: page.view.day.habits
                Row {
                    required property var modelData
                    spacing: 8
                    Gl { anchors.verticalCenter: parent.verticalCenter; size: 15; name: parent.modelData.done ? "check" : "clock"; color: parent.modelData.done ? Reward.done.bar : Theme.text3 }
                    Label { text: parent.modelData.title; size: 13 }
                }
            }
            Label { visible: !!page.sal.on; topPadding: 6; text: "Prayer times"; size: 13; font.weight: Font.Medium; color: Theme.accent }
            Repeater {
                model: page.sal.on ? page.view.day.prayers : []
                Item {
                    required property var modelData
                    width: parent.width; height: 28
                    Image { width: 24; height: 24; sourceSize: Qt.size(24, 24); anchors.verticalCenter: parent.verticalCenter; source: Theme.img("sky", parent.modelData.key) }
                    Label { x: 34; anchors.verticalCenter: parent.verticalCenter; text: parent.modelData.name; size: 13 }
                    Label { anchors.right: parent.right; anchors.rightMargin: 4; anchors.verticalCenter: parent.verticalCenter; text: Theme.time(parent.modelData.start); size: 13; color: Theme.text2 }
                }
            }
        }
    }
}
