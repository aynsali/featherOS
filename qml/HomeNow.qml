// The one large piece. It follows the day: a prayer that is on and not ticked, a boost while it runs, the next
// lesson, "done for today" once every quest is, and what to expect before there are lessons. The five prayers
// stand along its foot. It changes by itself only while nobody is about to press it (`busy`).
import QtQuick
import "."

HomePiece {
    id: hn
    property bool busy: false
    readonly property var sal: S.salah || ({})
    readonly property var days: sal.on ? sal.today || [] : []
    readonly property var missed: (sal.missed || [])[0] || null
    readonly property var due: (sal.ask || []).filter(function (p) { return p.running })[0] || null    // empty where only a parent ticks
    readonly property var b: (S.journey || {}).boost || ({left: 0})
    readonly property var next: Theme.nextLesson("")
    readonly property var quests: S.daily_quests || []
    readonly property int questsDone: quests.filter(function (q) { return q.done }).length

    readonly property string want: missed ? "missed" : due ? "prayer" : b.left > 0 ? "boost" : !next ? "none" : quests.length && questsDone === quests.length ? "done" : "lesson"
    property string kind: want
    function fits(k) { return k === "missed" ? !!missed : k === "prayer" ? !!due : k === "boost" ? b.left > 0 : k === "none" ? !next : !!next }
    function settle() { if (kind !== want && (!busy || !fits(kind))) kind = want }
    Component.onCompleted: kind = want        // from here on only settle() changes it
    onWantChanged: settle()
    onBusyChanged: settle()
    onKindChanged: if (!Reward.calm) arrive.restart()
    NumberAnimation { id: arrive; target: stage; property: "opacity"; from: 0; to: 1; duration: 260; easing.type: Easing.OutCubic }
    readonly property bool prays: kind === "prayer" || kind === "missed"

    readonly property bool lead: !Theme.frosted
    readonly property color ink: lead ? Theme.wLeadText : Theme.wText
    readonly property color ink2: lead ? Theme.tint(Theme.wLeadText, Theme.light ? 0.78 : 0.82) : Theme.wText2
    fill: lead ? Theme.wLead : Theme.wCard

    readonly property string subject: next ? next.subject || next.track : ""
    readonly property string group: !next ? "" : next.kind === "deeni" ? "ilm" : next.kind === "extra" ? "build" : next.kind ? "academic" : ""
    readonly property var unit: !next ? [] : (S.lessons || []).filter(function (l) { return l.track === hn.next.track && l.chapter === hn.next.chapter })
    readonly property int did: unit.filter(function (l) { return l.done }).length
    // the artwork has its own ground for each subject: blues, greens and warm tones
    readonly property int hue: { var n = 0; for (var i = 0; i < subject.length; i++) n += subject.charCodeAt(i); return [205, 170, 28, 45, 188][n % 5] }
    function plain(s) { return (s || "").replace(/[\\/|]/g, " ") || "x" }
    function study() { next ? sh.open("learn", next.id) : sh.open("learn") }
    function pressed() { prays ? sh.prayers() : study() }
    readonly property string verb: !next ? "Open Academic" : next.link ? "Get the class" : next.video && !next.class_done ? "Watch" : "Start"
    readonly property string times: b.x === 3 ? "Triple XP" : !b.x || b.x === 2 ? "Double XP" : b.x + " times the XP"
    readonly property real prayerLeft: due ? Math.max(0, due.end - M.now) : 0

    readonly property string ready: {     // what can be opened before there are lessons
        var n = ["english", "arabic", "typing"].filter(function (a) { return Theme.apps[a] && Theme.allowed(a) }).map(function (a) { return Theme.apps[a][0] })
        return !n.length ? "" : (n.length > 1 ? n.slice(0, -1).join(", ") + " and " + n[n.length - 1] + " are" : n[0] + " is") + " ready now"
    }

    readonly property int edge: Math.round(14 * u)
    readonly property int foot: days.length ? Math.round(72 * u) : 0
    readonly property int hour: new Date(M.now * 1000).getHours()
    says: prays ? "Prayers" : next ? "Start " + next.title : "Lessons"
    onClicked: pressed()

    Item {
        id: stage
        width: parent.width; height: parent.height - hn.foot
        Image {
            id: art
            x: parent.width - width - hn.edge; y: hn.edge; width: Math.round(parent.width * 0.42); height: parent.height - y - (hn.foot ? 0 : hn.edge)
            sourceSize: Qt.size(width, height); fillMode: Image.PreserveAspectFit
            readonly property string sky: hn.missed ? hn.missed.key : hn.due ? hn.due.key : ""
            source: width <= 0 || height <= 0 ? ""
                  : hn.prays ? (sky ? Theme.img("sky", sky) : "")
                  : hn.kind === "boost" ? Theme.img("thing", "bolt")
                  : hn.kind === "none" ? Theme.img("pic", "empty-lessons")
                  : hn.kind === "done" ? "image://art/pic/thing/stars"
                  : Theme.img("cover", "" + hn.hue, hn.plain(hn.subject) + "|" + hn.group + "|" + hn.plain(hn.subject)) + "/" + Math.round(18 * hn.u)
        }
        Column {
            id: words
            x: Math.round(28 * hn.u); y: Math.round(24 * hn.u); width: art.x - x - Math.round(20 * hn.u); spacing: Math.round(4 * hn.u)
            Label { width: parent.width; text: (hn.hour < 5 ? "Good night" : hn.hour < 12 ? "Good morning" : hn.hour < 17 ? "Good afternoon" : "Good evening") + (M.userName ? ", " + M.userName : ""); size: 15 * hn.u; color: hn.ink2; elide: Text.ElideRight; wrapMode: Text.NoWrap }
            Label {
                width: parent.width; size: (hn.kind === "lesson" && hn.next && hn.next.title.length > 34 ? 24 : 30) * hn.u; font.weight: Font.Bold; color: hn.ink; elide: Text.ElideRight; wrapMode: Text.WordWrap; maximumLineCount: 2; lineHeight: 1.05
                text: hn.kind === "missed" ? (hn.missed ? hn.missed.name : "") + " was missed" : hn.kind === "prayer" ? (hn.due ? hn.due.name : "") + " is on now"
                    : hn.kind === "boost" ? hn.times + " for " + Math.floor(hn.b.left / 60) + ":" + ("0" + hn.b.left % 60).slice(-2)
                    : hn.kind === "done" ? "Done for today" : hn.kind === "none" ? ((S.lessons || []).length ? "All lessons are finished" : "No lessons yet") : hn.next ? hn.next.title : ""
            }
            Label {
                width: parent.width; size: 15 * hn.u; color: hn.ink2; elide: Text.ElideRight; wrapMode: hn.kind === "none" || hn.kind === "missed" ? Text.WordWrap : Text.NoWrap; maximumLineCount: 2
                text: hn.kind === "missed" ? "Coins are going down until you make it up" : hn.kind === "prayer" ? (hn.due ? "until " + Theme.time(hn.due.end) : "")
                    : hn.kind === "boost" ? (hn.next ? hn.next.title : "") : hn.kind === "done" ? "Every quest is finished" : hn.kind === "none" ? "New ones show here when your parent adds them" : hn.subject + (far.roomy || hn.unit.length < 2 ? ", your next lesson" : ", " + hn.did + " of " + hn.unit.length + " done")
            }
        }
        Column {   // how far it is: the chapter, the prayer's time, or the day; in the middle of the room that is left
            id: far
            readonly property real value: hn.kind === "prayer" ? (hn.due ? hn.prayerLeft / Math.max(1, hn.due.end - hn.due.start) : 0) : hn.kind === "done" ? 1 : hn.unit.length > 1 ? hn.did / hn.unit.length : 0
            readonly property real low: words.y + words.height
            readonly property bool roomy: go.y - low > Math.round(58 * hn.u)      // a long title leaves no room: the count joins the subject
            visible: roomy && hn.kind !== "missed"
            x: words.x; width: words.width; spacing: Math.round(7 * hn.u)
            y: Math.round(low + (go.y - low - height) / 2)
            Label {
                width: parent.width; size: 13 * hn.u; color: hn.ink2; elide: Text.ElideRight; wrapMode: Text.NoWrap
                text: hn.kind === "none" ? hn.ready : hn.kind === "prayer" ? Theme.hm(hn.prayerLeft) + " left" : hn.kind === "done" ? S.today_xp + " XP today"
                    : hn.unit.length > 1 ? hn.did + " of " + hn.unit.length + " done in " + hn.next.chapter : hn.next && hn.next.mins ? "About " + hn.next.mins + " min" : ""
            }
            Rectangle {
                visible: hn.kind !== "none" && (hn.prays || hn.kind === "done" || hn.unit.length > 1)
                width: parent.width; height: Math.round(10 * hn.u); radius: height / 2; color: Theme.tint(hn.ink, 0.16)
                Rectangle { width: far.value > 0 ? Math.max(parent.height, parent.width * Math.min(1, far.value)) : 0; height: parent.height; radius: parent.radius
                    color: hn.kind === "done" ? (Theme.light ? Reward.done.bar : "#7ff0ac") : hn.lead ? hn.ink : Reward.xp.bar }
            }
        }
        GameButton {
            id: go
            x: words.x; y: art.y + art.height - height - Math.round(6 * hn.u); implicitHeight: Math.round(54 * hn.u); meaning: "xp"; words: 16 * hn.u
            implicitWidth: Math.round((hn.kind === "prayer" ? 140 : 210) * hn.u)
            icon: hn.prays ? "check" : hn.kind === "none" ? "book" : "play"
            paint: !hn.lead ? null : Theme.light ? ({fill: Theme.wLeadText, onFill: "#ffffff", bar: "#ffffff"}) : ({fill: "#ffffff", onFill: Theme.ok(0.25, 0.1, Theme.primary), bar: "#ffffff"})
            label: hn.kind === "missed" ? "Make it up" : hn.kind === "prayer" ? "Tick" : hn.kind === "done" ? "One more lesson" : hn.verb
            onClicked: hn.pressed()
        }
        Tap {   // a prayer's time is long: the lesson stays one press away
            visible: hn.kind === "prayer" && !!hn.next
            x: go.x + go.width + Math.round(12 * hn.u); y: go.y; width: Math.min(words.width - go.width - Math.round(12 * hn.u), Math.round(190 * hn.u)); height: Math.round(48 * hn.u); ringRadius: 18
            Accessible.name: "Start " + (hn.next ? hn.next.title : "")
            onClicked: hn.study()
            Rectangle { anchors.fill: parent; radius: 18; color: Theme.tint(hn.ink, parent.hovered ? 0.22 : 0.14) }
            Label { anchors.centerIn: parent; text: "Next lesson"; size: 15 * hn.u; font.weight: Font.DemiBold; color: hn.ink }
        }
    }
    Tap {
        visible: hn.foot > 0
        x: Math.round(8 * hn.u); width: parent.width - 2 * x; height: hn.foot - Math.round(8 * hn.u); y: parent.height - hn.foot + Math.round(3 * hn.u); ringRadius: height / 2
        Accessible.name: "Today's prayers"
        onClicked: sh.prayers()
        Row {
            x: Math.round(8 * hn.u); width: parent.width - 2 * x; height: parent.height
            Repeater {
                model: hn.days
                Item {
                    width: parent.width / 5; height: parent.height
                    Rectangle { visible: modelData.running; anchors.centerIn: parent; width: parent.width - Math.round(6 * hn.u); height: Math.round(50 * hn.u); radius: height / 2; color: hn.lead ? Theme.tint(hn.ink, 0.12) : Theme.wTrack }
                    Row {
                        anchors.centerIn: parent; spacing: Math.round(8 * hn.u)
                        Image { anchors.verticalCenter: parent.verticalCenter; width: Math.round(30 * hn.u); height: width; sourceSize: Qt.size(width, width); source: Theme.img("sky", modelData.key) }
                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            Label { text: modelData.name; size: 14 * hn.u; font.weight: Font.DemiBold; color: hn.ink }
                            Label { text: ({ontime: "On time", qadha: "Qadha", missed: "Missed", excused: "Excused"})[modelData.state] || Theme.time(modelData.start); size: 13 * hn.u; font.weight: modelData.state ? Font.DemiBold : Font.Normal
                                color: modelData.state === "missed" ? (Theme.light ? "#9c1c14" : "#ffc2ba") : hn.ink2 }
                        }
                    }
                }
            }
        }
    }
}
