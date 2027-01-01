// One lesson, filling the window, one step at a time: a class, a note, offline study or practice, and a finish
// that shows what was earned.
import QtQuick
import FeatherUI 1.0

Rectangle {
    id: play
    property var host
    property var thing: null
    property var cards: []
    property int step: 0
    property int hearts: 3
    property var finish: null          // {title, stars, xp, coins, again}
    property string err: ""
    property string good: ""
    property string because: ""       // why the last answer is what it is
    property bool busy: false
    property string chosen: ""
    property var picked: []
    property string typed: ""
    property int errors: 0
    property real began: 0
    property bool wasFull: false
    readonly property var card: cards[step] || ({})
    readonly property string type: thing ? thing.type : ""
    // the topic as it is now, so progress moves while the lesson is open
    readonly property var topic: {
        if (!thing) return null
        var found = null
        host.info.subjects.forEach(function (s) { s.chapters.forEach(function (c) { c.topics.forEach(function (t) { if (t.id === play.thing.topic) found = t }) }) })
        return found
    }
    readonly property bool quiz: !!topic && !!topic.pass   // judged by its score, so there are no hearts
    // how much gold this step has: -1 while it is not finished
    readonly property int gold: {
        if (!thing) return -1
        if (type === "check") return check && check.state === "approved" ? check.revised || 0 : -1
        if (!topic) return -1
        if (type === "video") return topic.video && topic.video.done ? topic.video.revised || 0 : -1
        if (type === "note") return topic.note && topic.note.read ? topic.note.revised || 0 : -1
        return topic.practice && topic.practice.done ? topic.practice.revised || 0 : -1
    }
    // reading a finished note again counts once it has been open long enough and read to the end
    property bool reread: false
    property bool waited: false
    Timer { id: reading; onTriggered: play.waited = true }
    function goldTitle(n) { return n >= 2 ? "Gold!" : n + " of 2 revisions" }
    // a click is all it was, so it counts once a parent agrees
    function sent(xp) { finish = {title: "Sent to your parent", stars: 0, xp: 0, coins: "", text: xp ? "Your " + xp + " XP arrives when they approve." : "It counts when they approve.", again: false} }
    readonly property var check: topic && type === "check" ? (topic.checks.filter(function (k) { return k.id === play.thing.check })[0] || null) : null

    visible: thing !== null
    // a cheer waits until the lesson is over
    readonly property bool sitting: thing !== null && !finish
    onSittingChanged: sh.hold("lesson-" + host.kind, sitting)
    Component.onDestruction: if (sitting) sh.hold("lesson-" + host.kind, false)
    color: Theme.s1
    z: 30
    MouseArea { anchors.fill: parent; hoverEnabled: true }

    function open(t) {
        if (!thing) { wasFull = sh.winIsFull(host.kind); sh.winFull(host.kind, true) }
        thing = t; finish = null; cards = []; step = 0; hearts = 3; clear()
        keys.forceActiveFocus()
        reread = false; waited = false; reading.stop()
        if (t.type === "note") Theme.act("note_open", {id: t.topic}, function (r) {
            play.reread = r.revise; reading.interval = r.need * 1000 + 300; reading.restart()
        })
        if (t.type === "practice") Theme.act("lesson", {id: t.topic}, function (l) {
            play.cards = l.cards; play.step = l.step; play.hearts = l.hearts; play.clear(); play.focusCard()
        }, function () { play.close() })
        enter.go()
    }
    function close() {
        thing = null; finish = null
        if (!wasFull) sh.winFull(host.kind, false)
    }
    function clear() { chosen = ""; picked = []; typed = ""; errors = 0; began = 0; err = ""; good = ""; answer.text = "" }
    function focusCard() { if (card.type === "type") answer.take(); else if (practice.item) practice.item.take(); else keys.forceActiveFocus() }
    function arabic(s) { return /[\u0600-\u06FF]/.test(s || "") }
    function escaped(s) { return s.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/ /g, "&nbsp;") }
    function send(value) {
        if (busy) return
        busy = true
        Theme.act("answer", {id: thing.topic, step: step, value: value}, answered, function () { play.busy = false })
    }
    // a program or a terminal task is run by the desktop first; the answer comes back the same way
    function tryIt(op, more) {
        if (busy) return
        busy = true; err = ""
        var args = {id: thing.topic, step: step}
        for (var k in more) args[k] = more[k]
        Theme.act(op, args, function (r) {
            if (r.blocked || r.busy) { play.busy = false; play.err = r.blocked || "Still working. Try Check again."; return }
            if (practice.item && op === "sys.code_check") { practice.item.fail = r.correct ? null : r.fail || null; practice.item.out = r.correct ? "" : r.out || "" }
            play.answered(r)
        }, function () { play.busy = false })
    }
    function answered(r) {
            play.busy = false
            var speed = r.drill ? r.drill.wpm + " words a minute, " + r.drill.acc + "% right. " : ""
            play.because = r.why || ""
            if (r.finished && r.passed === false) play.finish = {title: "Not passed yet", stars: 0, xp: 0, coins: "", text: "You got " + r.score + "%. " + r.need + "% passes this quiz. Look through it once more and try again.", again: true}
            else if (r.next) { play.step++; play.clear(); play.err = "Not quite. On to the next one."; wrong.restart(); play.focusCard() }
            else if (r.failed) play.finish = {title: "Out of hearts", stars: 0, xp: 0, coins: "", text: speed + "Read it through once more, then try again.", again: true}
            else if (!r.correct) {
                play.hearts = r.hearts
                if (practice.item && r.hearts <= 1) practice.item.hinted = true   // a second miss opens the hint
                play.err = (r.drill ? speed + "Aim for " + r.drill.need_wpm + " and " + r.drill.need_acc + "%. " : "Not quite. ") + r.hearts + (r.hearts === 1 ? " heart left." : " hearts left.")
                play.picked = []; play.typed = ""; play.errors = 0; play.began = 0; play.chosen = ""
                wrong.restart()
            } else if (r.finished) play.finish = {title: r.revised ? play.goldTitle(r.revised) : r.stars === 3 ? "Flawless!" : "Lesson complete", gold: r.revised || 0, stars: r.stars, xp: r.gained || 0, coins: Theme.coinWords(r.coins), text: speed, again: r.stars < 3}
            else {
                play.step++; play.clear(); play.good = speed || "Correct"
                shine.restart(); play.focusCard()
            }
    }
    function drillKey(e) {
        if (card.type !== "drill" || busy || e.text.length !== 1 || e.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier)) return
        e.accepted = true
        var want = card.text.charAt(typed.length)
        if (e.text !== want) { errors++; return }
        if (!began) began = Date.now()
        typed += want; err = ""
        if (typed.length === card.text.length) send(JSON.stringify({typed: typed, ms: Date.now() - began, errors: errors}))
    }
    // what the big button at the bottom does now
    readonly property var main: {
        if (!thing || finish) return null
        if (type === "note") return topic && topic.note && !topic.note.read ? (topic.note.waiting ? {label: "Continue", on: true} : {label: "Mark as read", on: true})
            : reread && waited && stage.atYEnd && topic && topic.note && !topic.note.revise_waiting ? {label: "Revise", on: true} : {label: "Continue", on: true}
        if (type === "check") {
            if (check && check.state === "approved" && check.may_revise) return {label: "Revise", on: true}
            if (!check || check.state === "waiting" || check.state === "approved") return {label: "Continue", on: true}
            return {label: check.approve === false ? "Mark as done" : "Ask a parent to approve", on: check.steps.every(function (s, i) { return !!check.ticks[i] })}
        }
        if (type === "video") return {label: "Continue", on: !!topic && !!topic.video && topic.video.done}
        if (card.type === "learn") return {label: "Continue", on: true}
        if (card.type === "choice") return {label: "Check", on: chosen !== ""}
        if (card.type === "type") return {label: "Check", on: answer.text !== ""}
        if (card.type === "order") return {label: "Check", on: picked.length > 0}
        if (card.type === "code") return {label: busy ? "Checking…" : "Check", on: !busy && !!practice.item && practice.item.changed}
        if (card.type === "term") return {label: busy ? "Checking…" : "Check", on: !busy && !!practice.item && practice.item.ready && !practice.item.waiting}
        return null
    }
    function press() {
        if (!main || !main.on) return
        if (type === "note") {
            if (main.label === "Mark as read") return Theme.act("note_read", {id: thing.topic}, function () { play.sent(10) })
            if (main.label === "Revise") return Theme.act("note_read", {id: thing.topic}, function (r) {
                play.reread = false
                if (r.waiting) play.sent(0)
                else play.forward()
            })
            return forward()
        }
        if (type === "check") {
            if (main.label === "Revise")
                return Theme.act("check_revise", {id: check.id}, function (r) {
                    if (r.waiting) play.sent(0)
                    else play.finish = {title: play.goldTitle(r.revised), gold: r.revised, stars: 0, xp: 0, coins: "", text: "", again: false}
                })
            if (check && check.state !== "waiting" && check.state !== "approved")
                return Theme.act("check_send", {id: check.id}, function () {
                    if (play.check.approve === false) play.finish = {title: "Done", stars: 0, xp: 0, coins: "", text: "This one pays no XP.", again: false}
                    else play.sent(play.check.xp)
                })
            return forward()
        }
        if (type === "video") return forward()
        if (card.type === "learn") return send("")
        if (card.type === "choice") return send(chosen)
        if (card.type === "type") return send(answer.text)
        if (card.type === "code") return tryIt("sys.code_check", {code: practice.item.code})
        if (card.type === "term") return tryIt("sys.term_check", {})
        if (card.type === "order") return send(picked.map(function (i) { return card.tiles[i] }).join(card.sep))
    }
    function forward() {
        var next = host.after(thing)
        if (next) open(next)
        else close()
    }

    FocusScope {
        id: keys
        Keys.onPressed: function (e) {
            if (e.key === Qt.Key_Escape) { e.accepted = true; play.close() }
            else if (e.key === Qt.Key_Return || e.key === Qt.Key_Enter) { e.accepted = true; if (play.finish) play.forward(); else play.press() }
            else if (play.card.type === "choice" && e.key >= Qt.Key_1 && e.key <= Qt.Key_9 && play.card.options[e.key - Qt.Key_1] !== undefined) { e.accepted = true; play.chosen = play.card.options[e.key - Qt.Key_1] }
            else play.drillKey(e)
        }
    }

    // ---------- the top: leave, how far, hearts ----------
    Item {
        id: top
        visible: !play.finish
        width: parent.width; height: 64
        IconBtn { x: 16; anchors.verticalCenter: parent.verticalCenter; icon: "close"; name: "Leave the lesson"; onClicked: play.close() }
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            x: 72; width: parent.width - 72 - (play.type === "practice" ? 130 : 72); height: 12; radius: 6; color: Theme.s3
            Rectangle {
                readonly property real value: play.type === "practice" ? play.step / Math.max(1, play.cards.length)
                    : play.type === "video" ? (play.topic && play.topic.video ? (play.topic.video.done ? 1 : play.topic.video.percent / 100) : 0)
                    : play.type === "check" && play.check ? play.check.ticks.filter(function (t) { return t }).length / Math.max(1, play.check.steps.length)
                    : play.topic && play.topic.note && play.topic.note.read ? 1 : 0
                width: value > 0 ? Math.max(12, parent.width * value) : 0; height: 12; radius: 6; color: play.host.tint
                Behavior on width { NumberAnimation { duration: 320; easing.type: Easing.OutCubic } }
                Rectangle { x: 6; y: 3; width: Math.max(0, parent.width - 12); height: 3; radius: 1.5; color: "#ffffff"; opacity: 0.35 }
            }
        }
        Pips { visible: play.type === "practice" && !play.quiz; anchors.right: parent.right; anchors.rightMargin: 24; anchors.verticalCenter: parent.verticalCenter; shape: "heart"; count: play.hearts }
    }

    // ---------- the step ----------
    Scroll {
        id: stage
        visible: !play.finish
        anchors.horizontalCenter: parent.horizontalCenter
        y: top.height + 8
        width: Math.min(720, parent.width - 48)
        height: parent.height - y - foot.height - 8
        spacing: 16
        Row {
            spacing: 10
            Rectangle { width: 32; height: 32; radius: 10; color: play.host.tint; Gl { anchors.centerIn: parent; size: 17; name: play.host.icon(play.type); color: play.host.tintInk } }
            Muted { anchors.verticalCenter: parent.verticalCenter; size: 12; text: play.thing ? play.thing.chapter + " · " + (play.quiz ? "Quiz" : play.thing.note) : "" }
        }
        Row {   // where this step stands on the way to gold
            visible: play.gold >= 0 && !practice.kind
            spacing: 10
            GoldMarks { level: Math.max(0, play.gold); anchors.verticalCenter: parent.verticalCenter }
            // waiting counts as not yet: the marks fill when a parent agrees
            Muted {
                anchors.verticalCenter: parent.verticalCenter; size: 12; color: play.gold >= 2 ? Theme.goldInk : Theme.text2
                readonly property bool asked: play.type === "note" ? !!play.topic && !!play.topic.note && !!play.topic.note.revise_waiting
                    : play.type === "check" && !!play.check && !!play.check.revise_waiting
                text: play.gold >= 2 ? "Gold." : asked ? "Your parent is checking your revision."
                    : play.gold === 1 ? "1 of 2 revisions. One more, on another day, turns it gold."
                    : "Done. Revise it on two other days to turn it gold."
            }
        }
        Label {
            width: parent.width; wrapMode: Text.Wrap; size: play.card.type === "learn" || practice.kind ? 18 : 24; lineHeight: 1.2
            text: !play.thing ? "" : play.type !== "practice" ? (play.check ? play.check.title : play.thing.title) : play.card.type === "learn" ? play.card.text : play.card.q || ""
        }
        Text {
            visible: play.type === "practice" && !!play.card.big
            width: parent.width; horizontalAlignment: Text.AlignHCenter
            text: play.card.big || ""; color: Theme.text; textFormat: Text.PlainText
            font.family: play.arabic(text) ? "Amiri Quran" : "Roboto"; font.pixelSize: 72
        }
        CodeBlock { visible: play.type === "practice" && !!play.card.code; width: parent.width; text: play.card.code || "" }
        Muted { visible: play.type === "practice" && play.card.type === "learn" && !!play.card.out; text: "It prints" }
        CodeBlock { visible: play.type === "practice" && play.card.type === "learn" && !!play.card.out; width: parent.width; text: play.card.out || "" }
        // made anew for each step, and gone with the lesson
        Loader {
            id: practice
            readonly property string kind: play.thing && !play.finish && play.type === "practice" && (play.card.type === "code" || play.card.type === "term") ? play.card.type : ""
            readonly property string key: kind ? kind + ":" + play.thing.topic + ":" + play.step : ""
            width: parent.width
            visible: kind !== ""
            active: false
            onKeyChanged: {
                active = false
                if (key === "") return
                if (kind === "code") setSource("PracticeCode.qml", {card: play.card, topic: play.thing.topic, step: play.step})
                else setSource("PracticeTerm.qml", {card: play.card, topic: play.thing.topic, step: play.step})
                active = true
            }
            onLoaded: { item.width = Qt.binding(function () { return practice.width }); item.take() }
        }

        // a class video
        Cover {
            visible: play.type === "video"
            width: parent.width; height: 300; corner: 24; hue: play.host.hue; group: play.host.kind; topic: play.thing ? play.thing.subject : ""; seed: play.thing ? play.thing.title : ""
            ClassDownload {
                visible: !!play.topic && !!play.topic.video && play.topic.video.link === true
                anchors.centerIn: parent; width: parent.width - 60
                topic: play.thing ? play.thing.topic : ""
                busy: visible && play.topic.video.busy === true; got: busy ? play.topic.video.got : 0
                error: visible ? play.topic.video.error : ""
                ink: "#ffffff"
            }
            Tap {
                visible: !!play.topic && !!play.topic.video && play.topic.video.link !== true
                anchors.centerIn: parent; width: 84; height: 84; ringRadius: 42
                enabled: M.playing === ""
                Accessible.name: "Play the class"
                onClicked: Theme.act("sys.class", {id: play.thing.topic})
                Rectangle { anchors.fill: parent; radius: 42; color: "#ffffff"; opacity: parent.hovered ? 1 : 0.92 }
                Gl { anchors.centerIn: parent; size: 36; name: M.playing !== "" ? "pause" : "play"; color: "#1b1446" }
            }
        }
        Muted {
            visible: play.type === "video" && !!play.topic && !!play.topic.video
            width: parent.width; horizontalAlignment: Text.AlignHCenter
            text: !visible ? "" : play.topic.video.done ? "Watched in full. Time taken " + Theme.span(play.topic.video.spent)
                : "Watched " + play.topic.video.percent + "%. XP comes when the whole class has played; skipped parts do not count."
        }

        // a note
        Rectangle {
            visible: play.type === "note" && !!play.topic && !!play.topic.note
            width: parent.width; height: words.height + 48; radius: 24; color: Theme.s2
            Label { id: words; x: 24; y: 24; width: parent.width - 48; text: play.topic && play.topic.note ? play.topic.note.text : ""; wrapMode: Text.Wrap; lineHeight: 1.6; size: 15 }
        }

        // offline study
        Muted { visible: !!play.check && play.check.state === "back"; width: parent.width; color: Theme.lesson; text: "Your parent sent this back. Do it again, then send it." }
        Muted {
            visible: play.type === "note" && !!play.topic && !!play.topic.note && !play.topic.note.read && (!!play.topic.note.waiting || !!play.topic.note.back)
            width: parent.width; color: play.topic && play.topic.note && play.topic.note.back ? Theme.lesson : Theme.text2
            text: play.topic && play.topic.note && play.topic.note.back ? "Your parent asked you to read it once more." : "Waiting for your parent."
        }
        Repeater {
            model: play.check ? play.check.steps : []
            Tap {
                width: parent.width; height: Math.max(60, word.height + 30); ringRadius: 18
                readonly property bool ticked: !!play.check && (play.check.state === "approved" || !!play.check.ticks[index])
                enabled: !!play.check && play.check.state !== "waiting" && play.check.state !== "approved"
                Accessible.name: modelData
                onClicked: Theme.act("check_tick", {id: play.check.id, step: index, on: !ticked})
                Rectangle { anchors.fill: parent; radius: 18; color: parent.ticked ? Theme.sel : Theme.s2 }
                Rectangle {
                    x: 16; anchors.verticalCenter: parent.verticalCenter
                    width: 28; height: 28; radius: 9
                    color: parent.ticked ? play.host.tint : "transparent"
                    border.width: parent.ticked ? 0 : 2; border.color: Theme.text3
                    Gl { anchors.centerIn: parent; size: 17; name: "check"; color: play.host.tintInk; visible: parent.parent.ticked }
                }
                Label { id: word; x: 58; width: parent.width - 74; anchors.verticalCenter: parent.verticalCenter; text: modelData; wrapMode: Text.Wrap }
            }
        }
        Muted {
            visible: !!play.check
            width: parent.width
            text: !play.check ? "" : play.check.approve === false ? (play.check.state === "approved" ? "Done. This one pays no XP." : "This one pays no XP.")
                : play.check.state === "waiting" ? "Waiting for your parent. Your " + play.check.xp + " XP arrives when they approve." : play.check.state === "approved" ? "Approved by your parent. " + play.check.xp + " XP added." : "+" + play.check.xp + " XP after a parent approves."
        }

        // pick one
        Repeater {
            model: play.card.type === "choice" ? play.card.options : []
            Tap {
                width: parent.width; height: play.arabic(modelData) ? 68 : 56; ringRadius: 18
                readonly property bool on: play.chosen === modelData
                Accessible.name: modelData
                onClicked: play.chosen = modelData
                Rectangle { anchors.fill: parent; radius: 18; color: parent.on ? Theme.sel : parent.hovered ? Theme.s3 : Theme.s2; border.width: parent.on ? 2 : 0; border.color: play.host.tint }
                Rectangle { x: 14; anchors.verticalCenter: parent.verticalCenter; width: 28; height: 28; radius: 9; color: parent.on ? play.host.tint : Theme.s3
                    Label { anchors.centerIn: parent; text: index + 1; size: 12; color: parent.parent.on ? play.host.tintInk : Theme.text2 } }
                Text { x: 56; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 72; elide: Text.ElideRight
                    text: modelData; textFormat: Text.PlainText; color: Theme.text; font.family: play.arabic(modelData) ? "Amiri Quran" : "Roboto"; font.pixelSize: play.arabic(modelData) ? 28 : 16 }
            }
        }

        Field { id: answer; visible: play.card.type === "type"; width: parent.width; implicitHeight: 56; color: Theme.s2; hint: "Type your answer"; onAccepted: play.press() }

        // put the pieces in order; Arabic runs from the right
        Rectangle {
            visible: play.card.type === "order"
            width: parent.width; height: Math.max(72, made.height + 24); radius: 20; color: Theme.s2
            Flow {
                id: made
                x: 12; y: 12; width: parent.width - 24; spacing: 8
                layoutDirection: play.arabic((play.card.tiles || [""])[0]) ? Qt.RightToLeft : Qt.LeftToRight
                Repeater {
                    model: play.card.type === "order" ? play.picked : []
                    Cta { ghost: true; label: play.card.tiles[modelData]; onClicked: play.picked = play.picked.filter(function (i) { return i !== modelData }) }
                }
            }
        }
        Flow {
            visible: play.card.type === "order"
            width: parent.width; spacing: 8
            Repeater {
                model: play.card.type === "order" ? play.card.tiles : []
                Cta { ghost: true; label: modelData; enabled: play.picked.indexOf(index) < 0; onClicked: play.picked = play.picked.concat([index]) }
            }
        }

        // type the line: only real key presses count
        Rectangle {
            visible: play.card.type === "drill"
            width: parent.width; height: line.height + 40; radius: 20; color: Theme.s2
            border.width: 2; border.color: keys.activeFocus ? play.host.tint : Theme.line
            Text {
                id: line
                x: 20; y: 20; width: parent.width - 40
                textFormat: Text.StyledText; wrapMode: Text.Wrap; font.family: "Geist Mono"; font.pixelSize: 24; color: Theme.text3
                text: {
                    if (play.card.type !== "drill") return ""
                    var t = play.card.text, at = play.typed.length
                    return "<font color='" + play.host.tint + "'>" + play.escaped(t.slice(0, at)) + "</font>"
                        + (at < t.length ? "<font color='" + Theme.text + "'><u>" + play.escaped(t.charAt(at)) + "</u></font>" : "") + play.escaped(t.slice(at + 1))
                }
            }
            MouseArea { anchors.fill: parent; onClicked: keys.forceActiveFocus() }
        }
        Muted {
            visible: play.card.type === "drill"
            width: parent.width; horizontalAlignment: Text.AlignHCenter
            text: "Start typing. Wrong keys: " + play.errors + ". To pass: " + (play.card.wpm || 0) + " words a minute, " + (play.card.acc || 0) + "% right."
        }
        Column {   // the keyboard, with the next key lit
            visible: play.card.type === "drill"
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 5
            Repeater {
                model: play.card.type === "drill" ? ["1234567890", "qwertyuiop", "asdfghjkl;", "zxcvbnm,.", " "] : []
                Row {
                    id: kb
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 5
                    readonly property string row: modelData
                    Repeater {
                        model: kb.row.split("")
                        Rectangle {
                            readonly property bool next: (play.card.text || "").charAt(play.typed.length).toLowerCase() === modelData
                            width: modelData === " " ? 220 : 38; height: 34; radius: 9
                            color: next ? play.host.tint : Theme.s3
                            Label { anchors.centerIn: parent; text: modelData.toUpperCase(); size: 13; color: parent.next ? play.host.tintInk : Theme.text2 }
                        }
                    }
                }
            }
        }
    }
    Enter { id: enter; item: stage; rise: 16; time: 260 }

    // ---------- the bottom: what happened, and the next step ----------
    Rectangle {
        id: foot
        visible: !play.finish
        anchors.bottom: parent.bottom
        width: parent.width; height: 92
        color: play.err !== "" ? (Theme.light ? "#ffe2dd" : "#4a1620") : play.good !== "" ? (Theme.light ? "#dcf5df" : "#123b25") : "transparent"
        Behavior on color { ColorAnimation { duration: 180 } }
        Rectangle { visible: play.err === "" && play.good === ""; width: parent.width; height: 1; color: Theme.line }
        Row {
            id: word2
            x: Math.max(24, (parent.width - 720) / 2); anchors.verticalCenter: parent.verticalCenter
            spacing: 10
            Gl { visible: play.err !== "" || play.good !== ""; anchors.verticalCenter: parent.verticalCenter; size: 26; name: play.err !== "" ? "x" : "check"; color: play.err !== "" ? "#ff8a80" : "#5ee08a" }
            Label { anchors.verticalCenter: parent.verticalCenter; width: foot.width - 360; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight; text: (play.err || play.good) + ((play.err || play.good) && play.because ? "  " + play.because : ""); size: 14; font.weight: Font.Medium }
        }
        GameButton {
            visible: play.main !== null
            anchors.right: parent.right; anchors.rightMargin: Math.max(24, (parent.width - 720) / 2); anchors.verticalCenter: parent.verticalCenter
            meaning: play.main && play.main.label === "Check" ? "xp" : "done"
            label: play.main ? play.main.label : ""
            icon: !play.main ? "" : play.main.label === "Continue" ? "forward" : "check"
            enabled: !!play.main && play.main.on && !play.busy
            onClicked: play.press()
        }
    }
    SequentialAnimation { id: wrong
        NumberAnimation { target: stage; property: "anchors.horizontalCenterOffset"; to: 10; duration: 50 }
        NumberAnimation { target: stage; property: "anchors.horizontalCenterOffset"; to: -10; duration: 80 }
        NumberAnimation { target: stage; property: "anchors.horizontalCenterOffset"; to: 0; duration: 60 } }
    SequentialAnimation { id: shine; PauseAnimation { duration: play.because ? 6000 : 1600 } ScriptAction { script: play.good = "" } }

    // ---------- the finish ----------
    Item {
        anchors.fill: parent
        visible: !!play.finish
        onVisibleChanged: if (visible) party.restart()
        readonly property var f: play.finish || ({title: "", stars: 0, xp: 0, coins: "", text: "", again: false})
        id: done
        property real t: 0
        NumberAnimation { id: party; target: done; property: "t"; from: 0; to: 1; duration: 1400 }
        Repeater {   // confetti, once
            model: done.f.stars > 0 || done.f.xp > 0 ? 36 : 0
            Rectangle {
                readonly property real a: index * 2.39996
                readonly property real far: 120 + (index * 53) % 260
                x: done.width / 2 + Math.cos(a) * far * Math.min(1, done.t * 1.8) - 4
                y: done.height * 0.3 + Math.sin(a) * far * 0.6 * Math.min(1, done.t * 1.8) + done.t * done.t * 180
                width: 8 + index % 3 * 3; height: 8; radius: index % 2 ? 4 : 2
                rotation: done.t * 360 + index * 40
                opacity: 1 - Math.max(0, done.t - 0.6) * 2.5
                color: ["#ffc94d", "#ff6f91", "#6fd3ff", "#7ee787", "#c9a7ff"][index % 5]
            }
        }
        Column {
            anchors.centerIn: parent
            width: Math.min(520, parent.width - 48)
            spacing: 18
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 112; height: 112; radius: 56; color: done.f.title === "Out of hearts" ? Theme.s3 : done.f.gold >= 2 ? "#e8bc45" : play.host.tint
                scale: 0.6 + 0.4 * Math.min(1, done.t * 3)
                Gl { anchors.centerIn: parent; size: 60; name: done.f.title === "Out of hearts" ? "heart-fill" : done.f.stars > 0 ? "trophy" : "check"; color: done.f.title === "Out of hearts" ? Theme.lesson : done.f.gold >= 2 ? "#3d2800" : play.host.tintInk }
            }
            Label { anchors.horizontalCenter: parent.horizontalCenter; text: done.f.title; size: 30; font.weight: Font.Medium; color: done.f.gold >= 2 ? Theme.goldInk : Theme.text }
            GoldMarks { visible: done.f.gold > 0; level: done.f.gold || 0; dot: 16; anchors.horizontalCenter: parent.horizontalCenter }
            Row {
                visible: done.f.stars > 0
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 8
                Repeater {
                    model: 3
                    Gl { size: index === 1 ? 56 : 44; anchors.verticalCenter: parent.verticalCenter; name: "star-fill"; color: index < done.f.stars ? "#ffc94d" : Theme.line2
                        scale: index < done.f.stars ? Math.max(0.2, Math.min(1, (done.t - 0.15 - index * 0.18) * 5)) : 1 }
                }
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 12
                Repeater {
                    model: [done.f.xp > 0 ? ["XP earned", "+" + Math.round(done.f.xp * Math.min(1, done.t * 1.5))] : null, done.f.coins ? ["In your chest", done.f.coins] : null].filter(function (x) { return x })
                    Rectangle {
                        width: Math.max(140, v.implicitWidth + 40); height: 76; radius: 22; color: Theme.s2
                        Muted { anchors.horizontalCenter: parent.horizontalCenter; y: 12; text: modelData[0]; size: 11 }
                        Label { id: v; anchors.horizontalCenter: parent.horizontalCenter; y: 34; text: modelData[1]; size: 22; font.weight: Font.Medium; color: play.host.tint }
                    }
                }
            }
            Muted { visible: done.f.text !== ""; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: done.f.text }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 12
                Cta { ghost: true; visible: done.f.again; label: "Try again"; implicitHeight: 48; onClicked: play.open(play.thing) }
                Cta { ghost: true; label: "Done"; implicitHeight: 48; onClicked: play.close() }
                Cta { visible: done.f.title !== "Out of hearts"; label: "Keep going"; implicitHeight: 48; icon: "forward"; onClicked: play.forward() }
            }
        }
    }
}
