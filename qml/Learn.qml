import QtQuick
import QtQuick.Layouts
import "."

Item {
    id: learn
    property string lesson
    property var cards: []
    property int step: 0
    property int hearts: 3
    property string title
    property string err
    property var result: null
    property bool busy: false
    readonly property var card: cards[step] || ({})

    property string topic          // a topic with a class: its own page first
    property string exam
    property string filter: "all"
    readonly property var shown: (S.lessons || []).filter(function (l) { return l.id === learn.topic })[0] || null
    readonly property bool own: (S.lessons || []).some(function (l) { return !!l.subject })
    readonly property bool browsing: !result && !lesson && !topic && !exam

    function openArg(a) { if (a.indexOf("exam:") === 0) sit(a.slice(5)); else choose(a) }
    function choose(id) {
        var l = (S.lessons || []).filter(function (x) { return x.id === id })[0]
        if (!l) return
        result = null; lesson = ""; exam = ""; topic = ""
        if (l.video && !l.locked) topic = id
        else start(id)
    }
    function sit(id) { result = null; lesson = ""; topic = ""; exam = id; paper.start(id) }
    function wanted(kind) { return filter === "all" || filter === kind }
    function start(id) {
        Theme.act("lesson", {id: id}, function (l) {
            learn.cards = l.cards; learn.step = l.step; learn.hearts = l.hearts; learn.title = l.title
            learn.err = ""; learn.result = null; learn.topic = ""; learn.lesson = id; answer.text = ""
            focusAnswer()
        })
    }
    function focusAnswer() { if (card.type === "type") answer.take() }
    function send(value) {
        if (busy) return
        busy = true
        Theme.act("answer", {id: lesson, step: step, value: value}, function (r) {
            learn.busy = false
            if (r.failed) learn.result = {title: "Out of hearts", text: "The lesson starts again from the top. Read it once more, then try again.", retry: learn.lesson}
            else if (!r.correct) { learn.hearts = r.hearts; learn.err = "Not quite. " + r.hearts + (r.hearts === 1 ? " heart left." : " hearts left."); shake.restart(); return }
            else if (r.finished) learn.result = {title: r.stars === 3 ? "Flawless" : "Lesson done", stars: r.stars,
                text: (r.gained ? "+" + r.gained + " XP. " : "") + (Theme.coinWords(r.coins) ? Theme.coinWords(r.coins) + " coins are in your chest." : "No new coins. Beat your best stars to earn more."),
                retry: r.stars < 3 ? learn.lesson : ""}
            else { learn.step++; learn.err = ""; answer.text = ""; learn.focusAnswer(); return }
            learn.lesson = ""; learn.err = ""
        }, function () { learn.busy = false })
    }

    Result {
        visible: learn.result !== null
        anchors.fill: parent
        result: learn.result || ({title: "", stars: 0, text: "", retry: ""})
        onBack: learn.result = null
        onAgain: learn.start(learn.result.retry)
    }

    Exam {
        id: paper
        visible: learn.exam !== ""
        anchors.fill: parent
        onBack: learn.exam = ""
    }

    // ---------- a topic with a class ----------
    ColumnLayout {
        id: page
        visible: !learn.result && !learn.lesson && !learn.exam && learn.shown !== null
        anchors.fill: parent
        spacing: 14
        RowLayout {
            spacing: 12
            Cta { ghost: true; small: true; label: "Back"; onClicked: learn.topic = "" }
            Label { Layout.fillWidth: true; text: learn.shown ? learn.shown.title : ""; size: 22; tight: -0.025; font.weight: Font.DemiBold; elide: Text.ElideRight }
        }
        Muted { Layout.fillWidth: true; text: learn.shown && learn.shown.subject ? learn.shown.subject + " · " + learn.shown.chapter : "" }
        Card {
            Layout.fillWidth: true
            implicitHeight: watch.height + 36
            Column {
                id: watch
                x: 20; y: 18
                width: parent.width - 40
                spacing: 12
                Label { text: "Class"; size: 16; font.weight: Font.DemiBold }
                Muted { width: parent.width; text: !learn.shown ? "" : learn.shown.class_done ? "You watched the whole class." : "You have watched " + (learn.shown.watched || 0) + "%. Parts you skip over do not count." }
                Bar { width: parent.width; value: learn.shown ? (learn.shown.class_done ? 1 : (learn.shown.watched || 0) / 100) : 0 }
                ClassDownload {
                    visible: !!learn.shown && learn.shown.link === true
                    width: parent.width
                    topic: learn.topic
                    busy: visible && !!learn.shown.download && learn.shown.download.busy; got: busy ? learn.shown.download.percent : 0
                    error: visible && learn.shown.download ? learn.shown.download.error : ""
                }
                Cta {
                    visible: !(learn.shown && learn.shown.link === true)
                    enabled: M.playing === ""
                    label: M.playing !== "" ? "Playing" : learn.shown && learn.shown.class_done ? "Watch again" : learn.shown && learn.shown.watched > 0 ? "Carry on watching" : "Watch the class"
                    onClicked: Theme.act("sys.class", {id: learn.topic})
                }
            }
        }
        Card {
            visible: learn.shown !== null && learn.shown.cards > 0
            Layout.fillWidth: true
            implicitHeight: ask.height + 36
            Column {
                id: ask
                x: 20; y: 18
                width: parent.width - 40
                spacing: 12
                Label { text: "Questions"; size: 16; font.weight: Font.DemiBold }
                Muted { width: parent.width; text: learn.shown ? "3 hearts · +" + learn.shown.xp + " XP" + (learn.shown.done ? " already earned" : "") : "" }
                Cta { label: learn.shown && learn.shown.done ? "Practise" : "Start"; onClicked: learn.start(learn.topic) }
            }
        }
        Item { Layout.fillHeight: true }
    }

    // ---------- the list ----------
    ColumnLayout {
        id: all
        visible: learn.browsing
        anchors.fill: parent
        spacing: 14
        RowLayout {
            Label { Layout.fillWidth: true; text: "Lessons"; size: 22; tight: -0.025; font.weight: Font.DemiBold }
            Muted { text: "3 hearts each. No mistakes gives 3 stars and the most coins."; wrapMode: Text.NoWrap; size: 13 }
        }
        Tabs {
            visible: learn.own || (S.exams || []).length > 0
            Layout.alignment: Qt.AlignHCenter
            list: [["all", "All"], ["academic", "Academic", "book"], ["deeni", "Deeni", "moon"], ["extra", "Extra-curricular", "spark"]]
            current: learn.filter
            onPicked: function (k) { learn.filter = k }
        }
        Scroll {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Label { visible: exams.count > 0; text: "Exams"; size: 16; font.weight: Font.DemiBold }
            Repeater {
                id: exams
                model: (S.exams || []).filter(function (e) { return learn.wanted(e.kind) })
                LessonRow {
                    number: index + 1; title: modelData.title
                    sub: [modelData.subject, modelData.chapter, modelData.topic].filter(Boolean).join(" · ") + " · " + modelData.total + " questions" + (modelData.minutes ? " · " + modelData.minutes + " min" : "")
                    done: modelData.best >= 0 && !modelData.running
                    enabled: modelData.running || modelData.left > 0
                    word: modelData.running ? "Carry on" : modelData.best < 0 ? "Start" : modelData.best + " of " + modelData.total + (modelData.left > 0 ? " · try again" : "")
                    onClicked: learn.sit(modelData.id)
                }
            }
            Repeater {
                model: Theme.tracks().filter(function (t) { return learn.wanted(t.kind) })
                Column {
                    id: path
                    width: parent.width
                    spacing: 10
                    readonly property var rows: (S.lessons || []).filter(function (l) { return l.track === modelData.track })
                    Row {
                        spacing: 8
                        Gl { visible: modelData.kind !== ""; size: 17; name: modelData.kind ? Theme.kinds[modelData.kind][0] : "book"; color: Theme.accent; anchors.verticalCenter: parent.verticalCenter }
                        Label { text: modelData.name; size: 16; font.weight: Font.DemiBold }
                        Muted { visible: modelData.kind !== ""; text: modelData.kind ? Theme.kinds[modelData.kind][1] : ""; size: 12; anchors.verticalCenter: parent.verticalCenter; wrapMode: Text.NoWrap }
                    }
                    Repeater {
                        model: path.rows
                        Column {
                            width: path.width
                            spacing: 10
                            Muted { visible: !!modelData.chapter && (index === 0 || path.rows[index - 1].chapter !== modelData.chapter); text: modelData.chapter || "" }
                            LessonRow {
                                number: index + 1; title: modelData.title
                                sub: (modelData.video ? (modelData.class_done ? "Class watched · " : modelData.watched > 0 ? "Class " + modelData.watched + "% · " : "Class · ") : "") + modelData.mins + " min · +" + modelData.xp + " XP"
                                done: modelData.done; enabled: !modelData.locked
                                stars: modelData.done ? modelData.stars : -1
                                word: modelData.done ? (modelData.stars < 3 ? "Improve" : "Practise") : modelData.locked ? "Locked" : "Start"
                                onClicked: learn.choose(modelData.id)
                            }
                        }
                    }
                }
            }
        }
    }

    // ---------- one lesson ----------
    ColumnLayout {
        id: one
        visible: !learn.result && !learn.exam && !!learn.lesson
        anchors.fill: parent
        spacing: 14
        RowLayout {
            spacing: 12
            Cta { ghost: true; small: true; label: "Back"; onClicked: learn.lesson = "" }
            Label { Layout.fillWidth: true; text: learn.title; size: 22; tight: -0.025; font.weight: Font.DemiBold; elide: Text.ElideRight }
            Pips { shape: "heart"; count: learn.hearts }
            Muted { text: (learn.step + 1) + " of " + learn.cards.length; wrapMode: Text.NoWrap }
        }
        Bar { Layout.fillWidth: true; value: learn.step / Math.max(1, learn.cards.length) }
        Scroll {
            id: question
            Layout.fillWidth: true
            Layout.fillHeight: true
            Label { visible: !!learn.card.challenge; text: "Challenge question"; size: 13; font.weight: Font.DemiBold; color: Theme.accent }
            Label { width: parent.width; text: learn.card.text || learn.card.q || ""; size: 16; font.weight: Font.DemiBold; wrapMode: Text.Wrap }
            CodeBlock { visible: !!learn.card.code; width: parent.width; text: learn.card.code || "" }
            Cta { visible: learn.card.type === "learn"; label: "Next"; onClicked: learn.send("") }
            Repeater {
                model: learn.card.type === "choice" ? learn.card.options : []
                Tap {
                    width: parent.width; height: 48; ringRadius: 18
                    onClicked: learn.send(modelData)
                    Rectangle { anchors.fill: parent; radius: 18; color: Theme.s1; border.color: parent.hovered ? Theme.accent : Theme.line }
                    Label { x: 16; width: parent.width - 32; anchors.verticalCenter: parent.verticalCenter; text: modelData; font.weight: Font.Medium; elide: Text.ElideRight }
                }
            }
            Row {
                visible: learn.card.type === "type"
                spacing: 12
                width: parent.width
                Field { id: answer; width: parent.width - check.width - 12; hint: "Your answer"; onAccepted: learn.send(text) }
                Cta { id: check; label: "Check"; onClicked: learn.send(answer.text) }
            }
            Label {
                text: learn.err; color: Theme.lesson; font.weight: Font.DemiBold; height: 20
                SequentialAnimation on x {
                    id: shake; running: false
                    NumberAnimation { to: 10; duration: 50 }
                    NumberAnimation { to: -8; duration: 70 }
                    NumberAnimation { to: 0; duration: 90 }
                }
            }
        }
    }

    Enter { id: toAll; item: all; rise: 16; from: 1; time: 450 }
    Enter { id: toOne; item: one; rise: 22; from: 0.98; time: 500 }
    Enter { id: toNext; item: question; rise: 16; from: 1; time: 420 }
    Enter { id: toTopic; item: page; rise: 22; from: 0.98; time: 500 }
    onTopicChanged: if (topic) toTopic.go()
    onLessonChanged: lesson ? toOne.go() : toAll.go()
    onStepChanged: if (lesson) toNext.go()
}
