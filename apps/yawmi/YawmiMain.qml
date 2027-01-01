// My day: the five stretches between the prayers, with the habits, routines and to-dos of each; the habits with
// their month; and every to-do. Ticking pays once a day, and the rules service decides how much.
import QtQuick
import FeatherUI 1.0

Item {
    id: page
    property var host: null
    property string tab: "today"
    readonly property var v: S.yawmi || ({blocks: [], items: [], auto: [], habits: [], tasks: [], hijri: {}, day: ""})
    readonly property var sal: S.salah || ({})
    readonly property var items: v.items || []
    readonly property int all: items.length + (v.auto || []).length
    readonly property int fin: items.filter(function (x) { return x.done }).length + (v.auto || []).filter(function (x) { return x.done }).length
    readonly property var colours: ({ontime: Reward.done.bar, qadha: Reward.coin.bar, missed: Reward.quest.bar, excused: Theme.text3})
    readonly property var words: ({ontime: "On time", qadha: "Qadha", missed: "Missed", excused: "Excused"})

    function openArg(a) {
        var p = String(a).split(":")
        if (p[0] === "add") sheet.begin(null, p[1] || "")
        else if (p[0] === "habits" || p[0] === "todos" || p[0] === "today") tab = p[0]
    }
    function tick(id, on, step) {
        var a = {id: id, on: on}
        if (step >= 0) a.step = step
        Theme.act("day_tick", a, function (got) {
            if (got.waiting) sh.note("Waiting for your parent")
        })
    }
    function ofBlock(k) { return items.filter(function (x) { return x.block === k }) }
    function clock(t) { return Theme.time(t) }
    function niceDay() { return v.day ? new Date(v.day + "T12:00:00").toLocaleDateString(Qt.locale("en_GB"), "dddd d MMMM") : "" }

    // ---------- down the side ----------
    Item {
        id: side
        width: 220; height: parent.height
        Column {
            x: 14; y: 6; width: parent.width - 24; spacing: 4
            Label { x: 8; width: parent.width - 8; text: page.niceDay(); size: 15; font.weight: Font.Bold; elide: Text.ElideRight }
            Label { x: 8; text: page.v.hijri.day ? page.v.hijri.day + " " + page.v.hijri.name + " " + page.v.hijri.year : ""; size: 12; color: Theme.text2 }
            Item { width: 1; height: 8 }
            Repeater {
                model: [["today", "Today", "sun"], ["habits", "Habits", "flame"], ["todos", "To-dos", "checklist"]]
                Tap {
                    required property var modelData
                    width: parent.width; height: 44; ringRadius: 22
                    Accessible.name: modelData[1]
                    onClicked: page.tab = modelData[0]
                    Rectangle { anchors.fill: parent; radius: 22; color: page.tab === parent.modelData[0] ? Theme.sel : parent.hovered ? Theme.s2 : "transparent" }
                    Gl { x: 14; anchors.verticalCenter: parent.verticalCenter; size: 18; name: parent.modelData[2]; color: Theme.text }
                    Label { x: 44; anchors.verticalCenter: parent.verticalCenter; text: parent.modelData[1]; size: 14 }
                }
            }
        }
        Column {
            x: 22; anchors.bottom: parent.bottom; anchors.bottomMargin: 16; width: parent.width - 36; spacing: 8
            Label { text: page.all ? page.fin + " of " + page.all + " done today" : "Nothing yet today"; size: 13; color: Theme.text2 }
            Bar { width: parent.width; implicitHeight: 8; radius: 4; value: page.fin / Math.max(1, page.all) }
            Cta { icon: "plus"; label: "Add"; onClicked: sheet.begin(null, "") }
        }
    }

    Rectangle {
        anchors.left: side.right; anchors.right: parent.right; anchors.rightMargin: 8; anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.bottomMargin: 8
        radius: 24; color: Theme.s2

        // ---------- today ----------
        Scroll {
            id: todayList
            visible: page.tab === "today"
            anchors.fill: parent; anchors.margins: 14
            spacing: 10
            Repeater {
                model: page.v.blocks
                Column {
                    id: part
                    required property var modelData
                    readonly property var prayer: (page.sal.today || []).filter(function (p) { return p.key === part.modelData.key })[0] || null
                    readonly property var list: page.ofBlock(modelData.key)
                    width: parent.width; spacing: 6
                    Rectangle {
                        width: parent.width; height: 58; radius: 20
                        color: part.modelData.now ? Theme.sel : Theme.inset
                        Image { x: 12; anchors.verticalCenter: parent.verticalCenter; width: 38; height: 38; sourceSize: Qt.size(38, 38); source: Theme.img("sky", part.modelData.key) }
                        Label { x: 62; y: 9; text: part.modelData.name; size: 16; font.weight: Font.Bold }
                        Label { x: 62; y: 32; text: page.clock(part.modelData.start) + " to " + page.clock(part.modelData.end); size: 12; color: Theme.text2 }
                        Label {
                            visible: !!page.sal.on && !!part.prayer && !!part.prayer.state
                            anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
                            text: visible ? page.words[part.prayer.state] + (part.prayer.review === "waiting" ? "  ·  waiting for your parent" : "") : ""
                            size: 13; font.weight: Font.Bold; color: visible ? page.colours[part.prayer.state] : Theme.text
                        }
                        Cta {
                            visible: !!page.sal.on && page.sal.mode !== "full" && !!part.prayer && !part.prayer.state && part.prayer.start <= M.now
                            small: true; label: "Tick prayer"
                            anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter
                            onClicked: sh.prayers()
                        }
                    }
                    Repeater {
                        model: part.list
                        YawmiRow { required property var modelData; it: modelData; width: part.width; onTick: function (on, step) { page.tick(it.id, on, step) }; onChange: sheet.begin(it, "") }
                    }
                    // between sunrise and Dhuhr no prayer is running, and the day says so
                    Label {
                        readonly property var next: page.v.blocks[1] || null
                        visible: part.modelData.here && !part.modelData.now && !!next
                        x: 6; width: part.width - 12; wrapMode: Text.Wrap; size: 12; color: Theme.text2
                        text: visible ? "Sunrise was at " + page.clock(part.modelData.end) + ". No prayer until " + next.name + " at " + page.clock(next.start) + "." : ""
                    }
                }
            }
            Label { visible: page.ofBlock("any").length > 0; x: 6; text: "Any time today"; size: 13; font.weight: Font.Medium; color: Theme.accent }
            Repeater {
                model: page.ofBlock("any")
                YawmiRow { required property var modelData; it: modelData; width: parent.width; onTick: function (on, step) { page.tick(it.id, on, step) }; onChange: sheet.begin(it, "") }
            }
            Label { visible: (page.v.auto || []).length > 0; x: 6; text: "From your learning, ticked by doing them"; size: 13; font.weight: Font.Medium; color: Theme.accent }
            Repeater {
                model: page.v.auto
                Rectangle {
                    required property var modelData
                    width: parent.width; height: 56; radius: 18; color: Theme.s3
                    Rectangle { x: 15; anchors.verticalCenter: parent.verticalCenter; width: 30; height: 30; radius: 15; color: parent.modelData.done ? Reward.done.fill : "transparent"; border.width: parent.modelData.done ? 0 : 2; border.color: Theme.text3
                        Gl { visible: parent.parent.modelData.done; anchors.centerIn: parent; size: 18; name: "check"; color: Reward.done.onFill } }
                    Image { x: 56; anchors.verticalCenter: parent.verticalCenter; width: 34; height: 34; sourceSize: Qt.size(34, 34); source: Theme.img("app", parent.modelData.app) }
                    Label { x: 100; y: parent.modelData.note ? 9 : 18; width: parent.width - x - 110; elide: Text.ElideRight; text: parent.modelData.title; size: 15; font.weight: Font.DemiBold }
                    Label { x: 100; y: 31; visible: !!parent.modelData.note; width: parent.width - x - 110; elide: Text.ElideRight; text: parent.modelData.note; size: 12; color: Theme.text2 }
                    Cta { visible: !parent.modelData.done; small: true; ghost: true; label: "Open"; anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter; onClicked: sh.open(parent.modelData.app) }
                }
            }
        }

        // ---------- habits ----------
        Scroll {
            visible: page.tab === "habits" && (page.v.habits || []).length > 0
            anchors.fill: parent; anchors.margins: 14
            Flow {
                width: parent.width; spacing: 12
                Repeater {
                    model: page.v.habits
                    Rectangle {
                        id: card
                        required property var modelData
                        readonly property bool today: page.items.some(function (x) { return x.id === card.modelData.id })
                        width: Math.floor((parent.width - 12) / 2); height: 252; radius: 24; color: Theme.s3
                        Image { x: 16; y: 16; width: 52; height: 52; sourceSize: Qt.size(52, 52); source: Theme.img("pic", "habit-" + card.modelData.icon) }
                        Label { x: 80; y: 18; width: parent.width - x - 50; elide: Text.ElideRight; text: card.modelData.title; size: 16; font.weight: Font.Bold }
                        Label { x: 80; y: 44; text: card.modelData.streak === 1 ? "1 day in a row" : card.modelData.streak ? card.modelData.streak + " days in a row" : "Not started yet"; size: 12; color: card.modelData.streak ? Theme.streak : Theme.text2 }
                        IconBtn { visible: card.modelData.by !== "parent"; anchors.right: parent.right; anchors.rightMargin: 8; y: 12; icon: "pencil"; name: "Change"; onClicked: sheet.begin(card.modelData, "") }
                        Row {
                            x: 16; y: 82; spacing: 5
                            Repeater { model: ["M", "T", "W", "T", "F", "S", "S"]; Label { required property string modelData; width: 22; horizontalAlignment: Text.AlignHCenter; text: modelData; size: 10; color: Theme.text3 } }
                        }
                        Grid {   // the last four weeks
                            x: 16; y: 100; columns: 7; spacing: 5
                            Repeater {
                                model: card.modelData.weeks
                                Rectangle {
                                    required property int modelData
                                    required property int index
                                    width: 22; height: 22; radius: 7
                                    color: modelData === 1 ? Reward.done.fill : modelData === 0 ? Theme.tint(Theme.text, 0.13) : "transparent"
                                    border.width: index === card.modelData.weeks.length - 1 ? 2 : 0; border.color: Theme.text2
                                }
                            }
                        }
                        Cta {
                            anchors.right: parent.right; anchors.rightMargin: 14; anchors.bottom: parent.bottom; anchors.bottomMargin: 14
                            visible: card.today; small: true; ghost: card.modelData.done; icon: card.modelData.done ? "check" : ""
                            label: card.modelData.done ? "Done today" : "Mark done"
                            onClicked: page.tick(card.modelData.id, !card.modelData.done, -1)
                        }
                    }
                }
            }
        }
        Empty {
            visible: page.tab === "habits" && !(page.v.habits || []).length
            anchors.centerIn: parent; width: parent.width
            picture: "habits"; title: "No habits yet"; line: "Pick one small thing to do each day and watch the days add up."
            action: "Add a habit"; onAct: { sheet.begin(null, ""); sheet.kind = "habit" }
        }

        // ---------- to-dos ----------
        Scroll {
            visible: page.tab === "todos" && (page.v.tasks || []).length > 0
            anchors.fill: parent; anchors.margins: 14
            spacing: 8
            Repeater {
                model: (page.v.tasks || []).slice().sort(function (a, b) { return (a.done - b.done) || (b.late - a.late) || (b.priority - a.priority) || String(a.due).localeCompare(String(b.due)) })
                YawmiRow {
                    required property var modelData
                    readonly property bool later: !page.items.some(function (x) { return x.id === modelData.id })
                    it: later ? Object.assign({}, modelData, {title: modelData.title + "  (" + new Date(modelData.due + "T12:00:00").toLocaleDateString(Qt.locale("en_GB"), "ddd d MMM") + ")"}) : modelData
                    width: parent.width
                    onTick: function (on, step) { if (later) sh.note("That one is for another day."); else page.tick(modelData.id, on, step) }
                    onChange: sheet.begin(modelData, "")
                }
            }
        }
        Empty {
            visible: page.tab === "todos" && !(page.v.tasks || []).length
            anchors.centerIn: parent; width: parent.width
            picture: "tasks"; title: "Your list is clear"; line: "Write down the next thing, so you do not have to keep it in your head."
            action: "Add a to-do"; onAct: sheet.begin(null, "")
        }
    }

    YawmiSheet { id: sheet; anchors.fill: parent; visible: false }
}
