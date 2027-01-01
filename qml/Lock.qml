// The lock screen, laid out like a login screen: the time, the child's picture and name, and what opens it.
import QtQuick
import "."

Rectangle {
    id: lock
    color: "#0c1014"
    property bool asking: false     // a parent is typing
    property bool secret: false     // the child's account has a password
    property string err: ""
    property int minutes: 30
    property bool over: false     // the minutes asked would go past today's maximum: ask once more
    readonly property bool full: S.day_max - Math.max(S.limit, S.used) < 60
    readonly property bool weekSpent: !!S.maxima && S.maxima.screen_week_spent === true
    property string spend: ""   // the token waiting for a yes
    readonly property string why: S.lock || "break"
    readonly property var words: ({parent: ["Locked by your parent", S.lock_note || "Ask them to unlock it."], bedtime: ["Time to sleep", "The computer opens again at " + S.settings.bed_off + "."],
                                   time: weekSpent ? ["This week's screen time is used up", "It starts again on Monday."]
                                         : [full ? "You've reached today's maximum" : "Screen time is used up", "Great work today. It opens again tomorrow."], break: ["On a break", "Your screen time is paused."]})[why] || ["Locked", ""]
    function reset() {
        asking = false; err = ""; spend = ""; minutes = 30; over = false; pw.text = ""; mine.text = ""
        sh.call("child_unlock", {}, function (ok, d) { lock.secret = ok && d.open === false; if (lock.secret && lock.why === "break") mine.take() })
    }
    function back() {
        if (!lock.secret) return sh.breakEnd()
        if (!mine.text) return
        sh.call("child_unlock", {password: mine.text}, function (ok, d) {
            if (ok && d.open) { mine.text = ""; lock.err = ""; sh.breakEnd() }
            else { lock.err = ok ? "" : d; mine.text = ""; shake.restart() }
        })
    }
    function go() {
        sh.call("parent_here", {password: pw.text, minutes: lock.minutes, over: lock.over}, function (ok, data) {
            if (ok && data && data.over) { lock.over = true; lock.err = data.week ? "That is past this week's maximum. Add it for this week?" : "That is past today's maximum of " + Theme.hm(data.max * 60) + ". Add it for today?" }
            else if (ok) lock.reset()
            else { lock.err = data; pw.text = ""; shake.restart() }
        })
    }
    onWhyChanged: if (visible) reset()
    Connections {
        target: sh
        function onLockShown() { lock.reset(); arrive.go() }
    }
    Enter { id: arrive; item: face; time: 260 }
    SequentialAnimation {
        id: shake
        NumberAnimation { target: nudge; property: "x"; to: -10; duration: 70 }
        NumberAnimation { target: nudge; property: "x"; to: 9; duration: 90 }
        NumberAnimation { target: nudge; property: "x"; to: -5; duration: 80 }
        NumberAnimation { target: nudge; property: "x"; to: 0; duration: 80 }
    }
    Image {
        anchors.fill: parent
        opacity: 0.45
        source: width > 0 ? Theme.img("wall", S.wall, "0") : ""
        sourceSize: Qt.size(width, height)
    }
    Item {
        id: face
        anchors.fill: parent
        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            y: Math.max(24, parent.height * 0.1)
            Label { anchors.horizontalCenter: parent.horizontalCenter; text: Theme.time(M.now); size: 64; font.weight: Font.Medium; color: "#ffffff" }
            Label { anchors.horizontalCenter: parent.horizontalCenter; text: Theme.date(M.now, "dddd d MMMM"); size: 15; color: "#e6ffffff" }
        }
        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            y: Math.max(190, parent.height * 0.38)
            spacing: 14
            ProfileCard {   // who is locked out: the same card as on the login screen
                anchors.horizontalCenter: parent.horizontalCenter
                width: 380; height: 140
                readonly property var mine: (S.journey || {}).profile || ({card: "dawn", frame: "plain", avatar: "robin"})
                card: mine.card || "dawn"; avatar: mine.avatar || "robin"; frame: mine.frame || "plain"
                name: M.userName || ""; level: S.level || 1; rank: S.rank || ""; art: S.rank_i || 0
                league: (S.journey || {}).league_on ? (S.league || {}).name || "" : ""
            }
            Column {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 2
                Label { anchors.horizontalCenter: parent.horizontalCenter; text: lock.words[0]; size: 15; font.weight: Font.Medium; color: "#ffffff" }
                Label { anchors.horizontalCenter: parent.horizontalCenter; text: lock.words[1]; size: 13; color: "#ccffffff" }
            }
            Item { width: 1; height: 2 }
            Column {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 12
                transform: Translate { id: nudge }
                Row {   // back from a break
                    visible: lock.why === "break" && lock.secret && !lock.asking
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 8
                    Field { id: mine; width: 260; secret: true; hint: "Your password"; icon: "lock"; onAccepted: lock.back() }
                    Cta { height: 44; label: "Unlock"; onClicked: lock.back() }
                }
                Row {   // a screen time token ends a "time is up" lock, after a yes
                    id: tokenRow
                    readonly property var mine: ((S.journey || {}).tokens || []).filter(function (t) { return t.kind === "screen" })
                    readonly property var first: mine.length ? mine[0] : null
                    visible: lock.why === "time" && first !== null && !lock.full && !lock.asking
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 8
                    Cta {
                        visible: lock.spend === ""
                        height: 44; icon: "clock"; enabled: !!tokenRow.first && tokenRow.first.state !== "asked"
                        label: !tokenRow.first ? "" : tokenRow.first.state === "asked" ? "Waiting for your parent" : "Use a " + tokenRow.first.minutes + " minute token"
                        onClicked: lock.spend = tokenRow.first.id
                    }
                    Cta { visible: lock.spend !== ""; ghost: true; height: 44; label: "Keep it"; onClicked: lock.spend = "" }
                    Cta {
                        visible: lock.spend !== ""; height: 44; label: "Yes, use it now"
                        onClicked: { var id = lock.spend; lock.spend = ""; sh.call("token_use", {id: id}, function (ok, d) { if (!ok) lock.err = d }) }
                    }
                }
                Cta { visible: lock.why === "break" && !lock.secret && !lock.asking; anchors.horizontalCenter: parent.horizontalCenter; label: "I am back"; onClicked: lock.back() }
                Row {   // a parent is typing
                    visible: lock.asking
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 8
                    Field { id: pw; width: 240; secret: true; hint: "Parent password"; icon: "shield"; onAccepted: lock.go() }
                    Rectangle {
                        width: seg.width + 8; height: 44; radius: 22; color: Theme.s2
                        Row {
                            id: seg
                            x: 4; anchors.verticalCenter: parent.verticalCenter
                            Repeater {
                                model: [15, 30, 60]
                                Tap {
                                    width: t.implicitWidth + 24; height: 36
                                    onClicked: { lock.minutes = modelData; lock.over = false; lock.err = ""; pw.take() }
                                    Rectangle { anchors.fill: parent; radius: 18; color: lock.minutes === modelData ? Theme.tonal : "transparent" }
                                    Label { id: t; anchors.centerIn: parent; text: modelData < 60 ? modelData + " min" : "1 hour"; size: 13; color: lock.minutes === modelData ? Theme.tonalText : Theme.text }
                                }
                            }
                        }
                    }
                    Cta { height: 44; label: lock.over ? "Add anyway" : "Unlock"; onClicked: lock.go() }
                }
            }
            Label { anchors.horizontalCenter: parent.horizontalCenter; height: 18; text: lock.err; size: 13; color: "#ffb4ab" }
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom; anchors.bottomMargin: 28
            spacing: 10
            Cta { visible: lock.why !== "break" && !lock.asking; ghost: true; label: "Parent is here"; icon: "shield"; onClicked: { lock.asking = true; pw.take() } }
            Cta { visible: lock.asking; ghost: true; label: "Cancel"; onClicked: lock.reset() }
            Cta { ghost: true; label: "Shut down"; icon: "power"; onClicked: Theme.act("power", {action: "off"}) }
        }
    }

    // the volume and brightness keys work here too; their level shows here
    Rectangle {
        id: meter
        property string kind: "sound"
        property var level
        x: parent.width - width - 16
        y: parent.height - height - 16
        width: 260; height: 48; radius: 24
        color: Theme.s2
        opacity: 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: 150 } }
        Gl { x: 18; anchors.verticalCenter: parent.verticalCenter; size: 18; name: meter.kind === "sound" ? "vol" : "sun" }
        Rectangle {
            x: 48; anchors.verticalCenter: parent.verticalCenter
            width: 190; height: 8; radius: 4
            color: Theme.s3
            Rectangle { height: 8; radius: 4; color: Theme.accent; width: typeof meter.level === "number" ? 190 * meter.level / 100 : 0 }
        }
        Timer { id: fade; interval: 1600; onTriggered: meter.opacity = 0 }
        Connections {
            target: sh
            ignoreUnknownSignals: true
            function onKeyLevel(kind, level) { meter.kind = kind; meter.level = level; meter.opacity = 1; fade.restart() }
        }
    }
}
