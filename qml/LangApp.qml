// A packaged learning app (English, Arabic, Typing): a winding path of lessons grouped by level, its own streak
// and progress beside it, and the lesson player with its five kinds of question.
import QtQuick
import "."

Item {
    id: app
    property string kind
    readonly property string text_: JSON.stringify((S.learn || {})[kind] || null)
    readonly property var info: JSON.parse(text_) || ({subjects: [], xp: 0, level: 1, into: 0, need: 150, streak: 0, week: [0, 0, 0, 0, 0, 0, 0]})
    readonly property var chapters: info.subjects.length ? info.subjects[0].chapters : []
    readonly property var tint: ({english: "#d94f70", arabic: "#1f8f6b", typing: "#4a63c8"})[kind] || Theme.accent
    readonly property int total: chapters.reduce(function (n, c) { return n + c.total }, 0)
    readonly property int done: chapters.reduce(function (n, c) { return n + c.done }, 0)

    property string lesson
    property var cards: []
    property int step: 0
    property int hearts: 3
    property string title
    property string err
    property var result: null
    property bool busy: false
    readonly property var card: cards[step] || ({})
    property var picked: []        // the pieces tapped so far, as places in card.tiles
    property string typed
    property int errors: 0
    property real began: 0

    function arabic(s) { return /[\u0600-\u06FF]/.test(s || "") }
    function clearCard() { picked = []; typed = ""; errors = 0; began = 0; err = ""; answer.text = "" }
    function focusCard() { if (card.type === "type") answer.take(); else if (card.type === "drill") keys.forceActiveFocus() }
    function start(id) {
        Theme.act("lesson", {id: id}, function (l) {
            app.cards = l.cards; app.step = l.step; app.hearts = l.hearts; app.title = l.title
            app.result = null; app.lesson = id; app.clearCard(); app.focusCard()
        })
    }
    function send(value) {
        if (busy) return
        busy = true
        Theme.act("answer", {id: lesson, step: step, value: value}, function (r) {
            app.busy = false
            var speed = r.drill ? r.drill.wpm + " words a minute, " + r.drill.acc + "% right. " : ""
            if (r.failed) app.result = {title: "Out of hearts", stars: 0, text: speed + "Read it through once more, then start again.", retry: app.lesson}
            else if (!r.correct) {
                app.hearts = r.hearts
                app.err = (r.drill ? speed + "Aim for " + r.drill.need_wpm + " and " + r.drill.need_acc + "%. " : "Not quite. ") + r.hearts + (r.hearts === 1 ? " heart left." : " hearts left.")
                app.picked = []; app.typed = ""; app.errors = 0; app.began = 0
                return
            } else if (r.finished) app.result = {title: r.stars === 3 ? "Flawless" : "Lesson done", stars: r.stars,
                text: speed + (r.gained ? "+" + r.gained + " XP. " : "") + (Theme.coinWords(r.coins) ? Theme.coinWords(r.coins) + " coins are in your chest." : ""),
                retry: r.stars < 3 ? app.lesson : ""}
            else {
                app.step++; app.clearCard(); app.focusCard()
                if (speed) app.err = speed
                return
            }
            app.lesson = ""
        }, function () { app.busy = false })
    }
    function key(e) {
        if (card.type !== "drill" || busy || e.text.length !== 1 || e.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier)) return
        e.accepted = true
        var want = card.text.charAt(typed.length)
        if (e.text !== want) { errors++; return }
        if (!began) began = Date.now()
        typed += want
        err = ""
        if (typed.length === card.text.length) send(JSON.stringify({typed: typed, ms: Date.now() - began, errors: errors}))
    }
    function escaped(s) { return s.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/ /g, "&nbsp;") }

    // ---------- the path ----------
    Item {
        visible: !app.lesson && !app.result
        anchors.fill: parent
        Scroll {
            id: path
            x: 16; y: 12
            width: parent.width - side.width - 48
            height: parent.height - 24
            spacing: 14
            Repeater {
                model: app.chapters
                Column {
                    id: chapter
                    width: parent.width
                    spacing: 10
                    readonly property var row: modelData
                    Rectangle {
                        width: parent.width
                        height: 64
                        radius: 18
                        color: modelData.closed ? Theme.s2 : app.tint
                        Column {
                            x: 18; anchors.verticalCenter: parent.verticalCenter
                            Label { text: modelData.module_title; size: 12; font.weight: Font.Bold; color: modelData.closed ? Theme.text2 : "#ffffff" }
                            Label { text: modelData.title; size: 19; font.weight: Font.DemiBold; color: modelData.closed ? Theme.text2 : "#ffffff" }
                        }
                        Row {
                            anchors.right: parent.right; anchors.rightMargin: 18; anchors.verticalCenter: parent.verticalCenter
                            spacing: 8
                            Gl { visible: chapter.row.closed; anchors.verticalCenter: parent.verticalCenter; size: 18; name: "lock"; color: Theme.text2 }
                            Label { anchors.verticalCenter: parent.verticalCenter; text: chapter.row.closed ? "Locked by your parent" : chapter.row.done + " of " + chapter.row.total
                                size: 14; color: chapter.row.closed ? Theme.text2 : "#ffffff" }
                        }
                    }
                    Repeater {
                        model: chapter.row.topics
                        Item {
                            width: chapter.width
                            height: 78
                            readonly property var p: modelData.practice || ({done: false, locked: true, stars: 0, xp: 0})
                            readonly property bool open: !p.locked && !chapter.row.closed
                            readonly property real swing: [0, 1, 1.5, 1, 0, -1, -1.5, -1][index % 8]
                            Tap {
                                id: node
                                x: parent.width / 2 - 34 + parent.swing * Math.min(70, parent.width / 9)
                                width: 68; height: 68; ringRadius: 34
                                enabled: parent.open
                                onClicked: app.start(modelData.id)
                                Rectangle { y: 6; width: 68; height: 62; radius: 31; color: parent.parent.open || parent.parent.p.done ? Qt.darker(app.tint, 1.4) : Theme.line2 }
                                Rectangle { y: node.pressed ? 4 : 0; width: 68; height: 62; radius: 31; color: parent.parent.open || parent.parent.p.done ? app.tint : Theme.s3 }
                                Gl { anchors.horizontalCenter: parent.horizontalCenter; y: (node.pressed ? 4 : 0) + 17; size: 28
                                    name: parent.parent.p.done ? "check" : parent.parent.open ? "star" : "lock"; color: parent.parent.open || parent.parent.p.done ? "#ffffff" : Theme.text3 }
                            }
                            Column {
                                readonly property bool toLeft: parent.swing > 0
                                x: toLeft ? node.x - width - 14 : node.x + node.width + 14
                                anchors.verticalCenter: node.verticalCenter
                                width: Math.min(190, parent.width / 2 - 60)
                                Label { width: parent.width; horizontalAlignment: parent.toLeft ? Text.AlignRight : Text.AlignLeft; text: modelData.title; size: 14; font.weight: Font.Medium; elide: Text.ElideRight
                                    color: parent.parent.open || parent.parent.p.done ? Theme.text : Theme.text3 }
                                Label { width: parent.width; horizontalAlignment: parent.toLeft ? Text.AlignRight : Text.AlignLeft; size: 12; color: Theme.text2
                                    text: parent.parent.p.done ? parent.parent.p.stars + " of 3 stars" : parent.parent.open ? "+" + parent.parent.p.xp + " XP" : "" }
                            }
                        }
                    }
                }
            }
        }
        Column {
            id: side
            anchors.right: parent.right; anchors.rightMargin: 16
            y: 12
            width: 250
            spacing: 12
            Card {
                width: parent.width; height: 92
                Art { x: 16; anchors.verticalCenter: parent.verticalCenter; size: 52; source: Theme.img("app", app.kind) }
                Column {
                    x: 82; anchors.verticalCenter: parent.verticalCenter
                    Label { text: app.info.streak + (app.info.streak === 1 ? " day" : " days"); size: 22; font.weight: Font.Bold; color: Theme.streak }
                    Muted { text: "streak in this app"; size: 12; wrapMode: Text.NoWrap }
                }
            }
            Card {
                width: parent.width; height: 88
                Column {
                    x: 16; y: 14; width: parent.width - 32; spacing: 7
                    Label { text: "Level " + app.info.level; font.weight: Font.DemiBold }
                    Bar { width: parent.width; fill: app.tint; value: app.info.into / app.info.need }
                    Muted { text: (app.info.need - app.info.into) + " XP to the next level"; size: 12 }
                }
            }
            Card {
                width: parent.width; height: 88
                Column {
                    x: 16; y: 14; width: parent.width - 32; spacing: 7
                    Label { text: "Curriculum"; font.weight: Font.DemiBold }
                    Bar { width: parent.width; fill: app.tint; value: app.total ? app.done / app.total : 0 }
                    Muted { text: app.done + " of " + app.total + " lessons finished"; size: 12 }
                }
            }
        }
    }

    Result {
        visible: app.result !== null
        anchors.fill: parent
        result: app.result || ({title: "", stars: 0, text: "", retry: ""})
        onBack: app.result = null
        onAgain: app.start(app.result.retry)
    }

    // ---------- one lesson ----------
    Item {
        id: one
        visible: !app.result && !!app.lesson
        anchors.fill: parent
        anchors.margins: 16
        Row {
            id: head
            spacing: 14
            Cta { ghost: true; small: true; label: "Back"; onClicked: app.lesson = "" }
            Label { anchors.verticalCenter: parent.verticalCenter; text: app.title; size: 18; font.weight: Font.DemiBold }
        }
        Row {
            anchors.right: parent.right; anchors.verticalCenter: head.verticalCenter; spacing: 12
            Pips { shape: "heart"; count: app.hearts }
            Label { text: (app.step + 1) + " of " + app.cards.length; color: Theme.text2 }
        }
        Bar { id: progress; y: head.height + 12; width: parent.width; fill: app.tint; implicitHeight: 10; radius: 5; value: app.step / Math.max(1, app.cards.length) }

        Scroll {
            y: progress.y + 26
            height: parent.height - y
            width: Math.min(660, parent.width)
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 14
            Label { width: parent.width; wrapMode: Text.Wrap; size: 17; font.weight: Font.DemiBold; text: app.card.text && app.card.type === "learn" ? app.card.text : app.card.q || "" }
            Text {
                visible: !!app.card.big
                width: parent.width; horizontalAlignment: Text.AlignHCenter
                text: app.card.big || ""; color: Theme.text; textFormat: Text.PlainText
                font.family: app.arabic(text) ? "Amiri Quran" : "Roboto"; font.pixelSize: 64
            }
            CodeBlock { visible: !!app.card.code; width: parent.width; text: app.card.code || "" }
            Cta { visible: app.card.type === "learn"; label: "Next"; onClicked: app.send("") }

            // pick one
            Repeater {
                model: app.card.type === "choice" ? app.card.options : []
                Tap {
                    width: parent.width; height: app.arabic(modelData) ? 64 : 48; ringRadius: 18
                    onClicked: app.send(modelData)
                    Rectangle { anchors.fill: parent; radius: 18; color: Theme.s1; border.width: 2; border.color: parent.hovered ? app.tint : Theme.line }
                    Text { anchors.centerIn: parent; width: parent.width - 32; horizontalAlignment: Text.AlignHCenter; elide: Text.ElideRight
                        text: modelData; textFormat: Text.PlainText; color: Theme.text; font.family: app.arabic(modelData) ? "Amiri Quran" : "Roboto"; font.pixelSize: app.arabic(modelData) ? 28 : 16 }
                }
            }

            // write it
            Row {
                visible: app.card.type === "type"
                width: parent.width; spacing: 12
                Field { id: answer; width: parent.width - check.width - 12; hint: "Your answer"; onAccepted: app.send(text) }
                Cta { id: check; label: "Check"; onClicked: app.send(answer.text) }
            }

            // tap the pieces in order; Arabic runs from the right
            Rectangle {
                visible: app.card.type === "order"
                width: parent.width; height: Math.max(64, made.height + 20); radius: 18; color: Theme.s1
                Flow {
                    id: made
                    x: 10; y: 10; width: parent.width - 20; spacing: 8
                    layoutDirection: app.arabic((app.card.tiles || [""])[0]) ? Qt.RightToLeft : Qt.LeftToRight
                    Repeater {
                        model: app.card.type === "order" ? app.picked : []
                        Cta { ghost: true; label: app.card.tiles[modelData]; onClicked: app.picked = app.picked.filter(function (i) { return i !== modelData }) }
                    }
                }
            }
            Flow {
                visible: app.card.type === "order"
                width: parent.width; spacing: 8
                Repeater {
                    model: app.card.type === "order" ? app.card.tiles : []
                    Cta { ghost: true; label: modelData; enabled: app.picked.indexOf(index) < 0; onClicked: app.picked = app.picked.concat([index]) }
                }
            }
            Cta {
                visible: app.card.type === "order"
                label: "Check"; enabled: app.picked.length > 0
                onClicked: app.send(app.picked.map(function (i) { return app.card.tiles[i] }).join(app.card.sep))
            }

            // type the line: only real key presses count, so nothing can be pasted in
            Rectangle {
                id: keys
                visible: app.card.type === "drill"
                width: parent.width; height: line.height + 36; radius: 18; color: Theme.s1
                border.width: 2; border.color: activeFocus ? app.tint : Theme.line
                Keys.onPressed: function (e) { app.key(e) }
                Text {
                    id: line
                    x: 18; y: 18; width: parent.width - 36
                    textFormat: Text.StyledText; wrapMode: Text.Wrap; font.family: "Geist Mono"; font.pixelSize: 24; color: Theme.text3
                    text: {
                        if (app.card.type !== "drill") return ""
                        var t = app.card.text, at = app.typed.length
                        return "<font color='" + app.tint + "'>" + app.escaped(t.slice(0, at)) + "</font>"
                            + (at < t.length ? "<font color='" + Theme.text + "'><u>" + app.escaped(t.charAt(at)) + "</u></font>" : "") + app.escaped(t.slice(at + 1))
                    }
                }
                MouseArea { anchors.fill: parent; onClicked: keys.forceActiveFocus() }
            }
            Muted {
                visible: app.card.type === "drill"
                width: parent.width
                text: (keys.activeFocus ? "Start typing. " : "Click the line, then type. ") + "Wrong keys: " + app.errors + ". To pass: " + (app.card.wpm || 0) + " words a minute, " + (app.card.acc || 0) + "% right."
            }
            // the keyboard, with the next key lit
            Column {
                visible: app.card.type === "drill"
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 5
                Repeater {
                    model: app.card.type === "drill" ? ["1234567890", "qwertyuiop", "asdfghjkl;", "zxcvbnm,.", " "] : []
                    Row {
                        id: kb
                        anchors.horizontalCenter: parent.horizontalCenter
                        spacing: 5
                        readonly property string row: modelData
                        Repeater {
                            model: kb.row.split("")
                            Rectangle {
                                readonly property bool next: (app.card.text || "").charAt(app.typed.length).toLowerCase() === modelData
                                width: modelData === " " ? 200 : 34; height: 30; radius: 8
                                color: next ? app.tint : Theme.s2
                                Label { anchors.centerIn: parent; text: modelData.toUpperCase(); size: 13; color: parent.next ? "#ffffff" : Theme.text2 }
                            }
                        }
                    }
                }
            }
            Label { visible: app.err !== ""; width: parent.width; wrapMode: Text.Wrap; text: app.err; color: Theme.lesson; font.weight: Font.DemiBold }
        }
    }
}
