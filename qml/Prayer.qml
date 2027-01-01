// The prayer sheet. It asks about every prayer that has no answer, and offers Qadha for a missed one. A choice
// takes a second press, because the child cannot change it afterwards.
import QtQuick
import "."

Rectangle {
    id: pr
    color: "#0c1014"
    readonly property var sal: S.salah || ({})
    readonly property var asked: sal.ask || []
    readonly property var missed: sal.missed || []
    readonly property var rows: asked.concat(missed)
    readonly property bool owes: asked.some(function (p) { return !p.running })
    property string armed: ""   // "date key answer" waiting for the second press
    property string err: ""
    property real now: Date.now() / 1000

    function when(p) {
        var day = p.date === S.day ? "Today" : new Date(p.date + "T12:00:00").toLocaleDateString(Qt.locale("en_GB"), "ddd d MMMM")
        return day + " · " + Theme.time(p.start) + " to " + Theme.time(p.end)
    }
    function note(p) {
        if (p.state === "missed") return "Missed. Pray it as qadha, then press Qadha."
        if (p.running) return "Its time is running."
        return "Its time has ended. What happened?"
    }
    function choices(p) {
        if (p.state === "missed") {
            var wait = Math.ceil((p.qadha_at - pr.now) / 60)
            return [{answer: "done", label: wait > 0 ? "Qadha in " + wait + " min" : "Qadha", off: wait > 0}]
        }
        if (p.running) return pr.owes ? [{answer: "ontime", label: "Prayed"}] : [{answer: "ontime", label: "Prayed"}, {answer: "later", label: "Not yet"}]
        return [{answer: "ontime", label: "On time"}, {answer: "qadha", label: "Qadha"}, {answer: "missed", label: "Missed"}]
    }
    function press(p, answer) {
        if (answer === "later") { pr.armed = ""; sh.prayerLater(); return }
        var id = p.date + " " + p.key + " " + answer
        if (pr.armed !== id) { pr.armed = id; pr.err = ""; return }
        pr.armed = ""
        var op = answer === "done" ? "salah_qadha" : "salah_answer"
        sh.call(op, {date: p.date, key: p.key, answer: answer}, function (ok, d) { pr.err = ok ? "" : d })
    }

    Timer { interval: 1000; running: pr.visible; repeat: true; triggeredOnStart: true; onTriggered: pr.now = Date.now() / 1000 }
    Connections {
        target: sh
        function onPrayerShown() { pr.armed = ""; pr.err = ""; arrive.go() }
    }
    Enter { id: arrive; item: face; time: 260 }

    Image {
        anchors.fill: parent
        opacity: 0.35
        source: width > 0 ? Theme.img("wall", S.wall, "0") : ""
        sourceSize: Qt.size(width, height)
    }
    Item {
        id: face
        anchors.fill: parent
        Column {
            id: head
            anchors.horizontalCenter: parent.horizontalCenter
            y: Math.max(24, pr.height * 0.07)
            spacing: 4
            Label { anchors.horizontalCenter: parent.horizontalCenter; text: "Prayers"; size: 34; font.weight: Font.Medium; color: "#ffffff" }
            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                readonly property var h: pr.sal.hijri || ({})
                text: Theme.date(pr.now, "dddd d MMMM") + " · " + (h.day || "") + " " + (h.name || "") + " " + (h.year || "") + " · " + (pr.sal.place || "")
                size: 14; color: "#d9ffffff"
            }
            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: pr.owes
                text: "The desktop opens when every prayer whose time has ended is answered."
                size: 13; color: "#b3ffffff"
            }
        }
        ListView {
            id: list
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: head.bottom; anchors.topMargin: 24
            anchors.bottom: foot.top; anchors.bottomMargin: 16
            width: Math.min(760, pr.width - 48)
            clip: true
            spacing: 10
            boundsBehavior: Flickable.StopAtBounds
            model: pr.rows
            delegate: Rectangle {
                id: row
                readonly property var p: modelData
                width: list.width; height: 84; radius: 24
                color: Theme.s2
                Image {
                    x: 16; anchors.verticalCenter: parent.verticalCenter
                    width: 52; height: 52; sourceSize: Qt.size(52, 52)
                    source: Theme.img("sky", row.p.key)
                }
                Column {
                    anchors.left: parent.left; anchors.leftMargin: 84
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2
                    Row {
                        spacing: 10
                        Label { text: row.p.name; size: 19; font.weight: Font.DemiBold; color: row.p.state === "missed" ? Theme.lesson : Theme.text }
                        Label { anchors.baseline: parent.children[0].baseline; text: pr.when(row.p); size: 12; color: Theme.text2 }
                    }
                    Label { text: pr.note(row.p); size: 13; color: Theme.text2 }
                }
                Row {
                    anchors.right: parent.right; anchors.rightMargin: 18
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 8
                    Repeater {
                        model: pr.choices(row.p)
                        Cta {
                            readonly property string id_: row.p.date + " " + row.p.key + " " + modelData.answer
                            height: 40
                            enabled: !modelData.off
                            ghost: pr.armed !== id_
                            label: pr.armed === id_ ? "Sure? " + modelData.label : modelData.label
                            onClicked: pr.press(row.p, modelData.answer)
                        }
                    }
                }
            }
            Label {
                anchors.centerIn: parent
                visible: pr.rows.length === 0
                text: (pr.sal.waiting || 0) > 0 ? "Your parent marks your prayers. Waiting for your parent." : "Nothing is waiting. All prayers so far are answered."
                size: 15; color: "#e6ffffff"
            }
        }
        Column {
            id: foot
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom; anchors.bottomMargin: 28
            spacing: 10
            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                height: 18; size: 13
                color: pr.err ? "#ffb4ab" : "#b3ffffff"
                text: pr.err ? pr.err : pr.armed ? "Press again to confirm. Only your parent can change it."
                      : pr.sal.mode === "partial" ? "Your parent checks every answer." : ""
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 10
                Cta { visible: !pr.owes; label: "Close"; onClicked: sh.prayerLater() }
                Cta { ghost: true; label: "Lock"; icon: "lock"; onClicked: sh.breakStart() }
                Cta { ghost: true; label: "Shut down"; icon: "power"; onClicked: Theme.act("power", {action: "off"}) }
            }
        }
    }
}
