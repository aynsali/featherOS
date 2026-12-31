// One study app: Academic, Ilm or Build. Today, Subjects, Exams and Progress, all drawn from what the rules service says.
import QtQuick
import QtQuick.Layouts
import "."

Rectangle {
    id: app
    property string kind: "academic"
    property string view: "today"
    property var open: null          // {topic, type, check} while one thing is open
    property string exam
    property string subjectId

    StudyStyle { id: look; kind: app.kind }
    color: "transparent"
    // the window's lower corners stay round: the colour runs up under the title bar, past the clip
    Item { anchors.fill: parent; clip: true; Rectangle { y: -30; width: parent.width; height: parent.height + 30; radius: 16; color: look.bg } }

    // rebuilt only when something in it really changed, so scrolling and typing are never disturbed
    readonly property string text_: JSON.stringify((S.learn || {})[kind] || null)
    readonly property var info: JSON.parse(text_) || ({subjects: [], xp: 0, level: 1, into: 0, need: 150, count: 0, week: [0, 0, 0, 0, 0, 0, 0], streak: 0})
    readonly property var title: ({academic: "Academic", ilm: "Ilm", build: "Build"})
    readonly property var exams: (S.exams || []).filter(function (e) { return (e.kind === "deeni" ? "ilm" : e.kind === "extra" ? "build" : "academic") === app.kind })

    // every single thing to do, in the parent's order
    readonly property var things: {
        var out = []
        info.subjects.forEach(function (s) {
            s.chapters.forEach(function (c) {
                c.topics.forEach(function (t) {
                    var from = {subject: s.title, chapter: c.title, topic: t.title, id: t.id}
                    function add(type, more) { var o = {type: type, check: "", title: t.title, locked: false, done: false, state: "", word: "", note: ""}; for (var k in from) o[k] = from[k]; for (var m in more) o[m] = more[m]; if (c.closed) { o.locked = true; if (!o.done) o.word = "Locked" } out.push(o) }
                    if (t.video) add("video", {done: t.video.done, locked: t.video.locked && !t.video.done, note: "Video class",
                        state: t.video.done ? "done" : "", word: t.video.done ? "Done" : t.video.locked ? "Locked" : t.video.link ? "Download" : t.video.percent > 0 ? t.video.percent + "% watched" : "+15 XP"})
                    if (t.note) add("note", {done: t.note.read, note: "Note", state: t.note.read ? "done" : "", word: t.note.read ? "Read" : "+10 XP"})
                    if (t.practice) add("practice", {done: t.practice.done, locked: t.practice.locked, note: "Practice",
                        state: t.practice.done ? "done" : "", word: t.practice.done ? t.practice.stars + " of 3 stars" : t.practice.locked ? "Locked" : "+" + t.practice.xp + " XP"})
                    t.checks.forEach(function (k) {
                        add("check", {check: k.id, title: k.title, done: k.state === "approved", note: "Offline study",
                            state: k.state === "approved" ? "done" : k.state === "waiting" ? "wait" : k.state === "back" ? "back" : "",
                            word: k.state === "approved" ? "Done" : k.state === "waiting" ? "Waiting for parent" : k.state === "back" ? "Try again" : "+" + k.xp + " XP"})
                    })
                })
            })
        })
        return out
    }
    readonly property int waiting: things.filter(function (x) { return x.state === "wait" }).length
    readonly property var next: {
        var left = things.filter(function (x) { return !x.done && !x.locked && x.state !== "wait" })
        return left.concat(things.filter(function (x) { return x.state === "wait" })).slice(0, 5)
    }
    readonly property var shelves: {
        var out = []
        info.subjects.forEach(function (s) {
            s.chapters.forEach(function (c) {
                if (!c.total) return
                var w = 0
                c.topics.forEach(function (t) { t.checks.forEach(function (k) { if (k.state === "waiting") w++ }) })
                out.push({title: c.title, done: c.done, total: c.total, waiting: w})
            })
        })
        return out
    }

    function topic(id) {
        for (var i = 0; i < info.subjects.length; i++)
            for (var j = 0; j < info.subjects[i].chapters.length; j++)
                for (var k = 0; k < info.subjects[i].chapters[j].topics.length; k++)
                    if (info.subjects[i].chapters[j].topics[k].id === id) return info.subjects[i].chapters[j].topics[k]
        return null
    }
    function show(x) {
        exam = ""
        open = {topic: x.id, type: x.type, check: x.check || ""}
        if (x.type === "practice") quiz.start(x.id)
    }
    function sit(id) { view = "exams"; open = null; exam = id; paper.start(id) }
    function openArg(a) {
        if (a.indexOf("exam:") === 0) return sit(a.slice(5))
        var t = topic(a)
        if (!t) return
        view = "subjects"
        show({id: a, type: t.video && !t.video.done ? "video" : t.practice ? "practice" : t.note ? "note" : "video", check: ""})
    }
    function go(v) { view = v; open = null; exam = "" }

    readonly property bool wide: width >= 640
    readonly property var pages: [["today", "Today", "sun"], ["subjects", "Curriculum", "book"], ["exams", "Exams", "doc"], ["progress", "Progress", "target"]]

    // ---------- the sidebar, or a row of tabs in a narrow window ----------
    Rectangle {
        id: side
        visible: app.wide
        width: app.wide ? 176 : 0
        height: parent.height
        color: "transparent"
        Item { anchors.fill: parent; clip: true; Rectangle { y: -30; width: parent.width + 30; height: parent.height + 30; radius: 16; color: look.side } }
        Column {
            x: 10; y: 16; width: parent.width - 20
            spacing: 4
            Repeater {
                model: app.pages
                Tap {
                    width: parent.width; height: 40; ringRadius: 12
                    readonly property bool here: app.view === modelData[0]
                    onClicked: app.go(modelData[0])
                    Rectangle { anchors.fill: parent; radius: height / 2; color: parent.here ? look.accent : parent.hovered ? Theme.line : "transparent" }
                    Gl { x: 12; anchors.verticalCenter: parent.verticalCenter; size: 16; name: modelData[2]; color: parent.here ? look.ink : Theme.text2 }
                    Label { x: 38; anchors.verticalCenter: parent.verticalCenter; text: modelData[1]; size: 14; font.weight: Font.Medium; color: parent.here ? look.ink : Theme.text2 }
                }
            }
        }
        Rectangle {
            x: 10; width: parent.width - 20
            anchors.bottom: parent.bottom; anchors.bottomMargin: 12
            height: 82; radius: 16; color: look.card
            visible: parent.height > 340
            Column {
                x: 14; y: 12; width: parent.width - 28; spacing: 6
                Label { text: "Level " + app.info.level; font.weight: Font.DemiBold }
                Bar { width: parent.width; fill: look.accent; value: app.info.into / app.info.need }
                Muted { text: (app.info.need - app.info.into) + " XP to go"; size: 12 }
            }
        }
    }
    Row {
        id: tabs
        visible: !app.wide
        anchors.horizontalCenter: parent.horizontalCenter
        y: 10
        spacing: 6
        Repeater {
            model: app.pages
            StudyButton { st: look; small: true; quiet: app.view !== modelData[0]; label: modelData[1]; onClicked: app.go(modelData[0]) }
        }
    }

    Item {
        id: body
        anchors.fill: parent
        anchors.leftMargin: side.width + 20
        anchors.rightMargin: 12
        anchors.topMargin: app.wide ? 18 : 54
        anchors.bottomMargin: 12

        // ---------- today ----------
        Scroll {
            anchors.fill: parent
            visible: app.view === "today" && !app.open
            spacing: 14
            StudyTitle { st: look; width: parent.width; text: { var h = new Date(M.now * 1000).getHours(); return h < 12 ? "Good morning" : h < 17 ? "Good afternoon" : "Good evening" } }
            Muted { width: parent.width; text: app.things.length === 0 ? "Nothing here yet. Your parent adds lessons from the dashboard." : app.next.some(function (x) { return x.state !== "wait" }) ? "Pick up where you left off." : "Nothing left to do for now." }
            Grid {
                id: today
                width: parent.width
                columns: width >= 600 ? 2 : 1
                columnSpacing: 14
                rowSpacing: 14
                Column {
                    width: today.columns === 2 ? (today.width - 14) * 0.54 : today.width
                    spacing: 10
                    Rectangle {
                        width: parent.width
                        height: picture.height + 56
                        radius: 20
                        gradient: Gradient { GradientStop { position: 0; color: look.hero1 } GradientStop { position: 1; color: look.hero2 } }
                        StudyArt {
                            id: picture
                            st: look
                            y: 8; x: 4; width: parent.width - 8; height: implicitHeight
                            chapters: app.shelves
                            count: app.info.count
                            waiting: app.waiting
                        }
                        StudyTitle { st: look; x: 16; anchors.bottom: parent.bottom; anchors.bottomMargin: 14; size: 17; color: look.heroText; text: app.kind === "academic" ? "Your shelf" : app.kind === "ilm" ? "Your mosaic" : "Your tower" }
                        Label {
                            anchors.right: parent.right; anchors.rightMargin: 16; anchors.bottom: parent.bottom; anchors.bottomMargin: 16
                            size: 12; color: look.heroText; opacity: 0.75
                            text: app.waiting ? app.waiting + " waiting for a parent" : app.info.count + (app.info.count === 1 ? " thing done" : " things done")
                        }
                    }
                    Row {
                        width: parent.width
                        spacing: 10
                        Repeater {
                            model: [[app.info.streak + (app.info.streak === 1 ? " day" : " days"), "Streak here"], [Math.floor(((S.apps || {})[app.title[app.kind]] || 0) / 60) + " min", "Open today"], ["" + app.info.xp, "XP here"]]
                            Rectangle {
                                width: (parent.width - 20) / 3; height: 62; radius: 16; color: look.card
                                Label { x: 12; y: 9; size: 18; text: modelData[0]; font.weight: Font.Medium }
                                Muted { x: 12; y: 36; text: modelData[1]; size: 12 }
                            }
                        }
                    }
                }
                Column {
                    width: today.columns === 2 ? (today.width - 14) * 0.46 : today.width
                    spacing: 8
                    visible: app.next.length > 0
                    StudyTitle { st: look; size: 17; text: "Up next" }
                    Repeater {
                        model: app.next
                        StudyRow {
                            st: look; type: modelData.type; title: modelData.title
                            sub: modelData.subject + " · " + modelData.note
                            word: modelData.word; state_: modelData.state
                            onClicked: app.show(modelData)
                        }
                    }
                }
            }
        }

        // ---------- subjects ----------
        Scroll {
            anchors.fill: parent
            visible: app.view === "subjects" && !app.open
            readonly property var subject: app.info.subjects.filter(function (s) { return s.id === app.subjectId })[0] || app.info.subjects[0] || null
            id: list
            StudyTitle { st: look; text: "Curriculum" }
            Muted { visible: !list.subject; width: parent.width; text: "Nothing here yet. Your parent adds a curriculum from the dashboard." }
            Flow {
                width: parent.width
                spacing: 6
                Repeater {
                    model: app.info.subjects
                    StudyButton { st: look; small: true; label: modelData.title; quiet: !list.subject || list.subject.id !== modelData.id; onClicked: app.subjectId = modelData.id }
                }
            }
            Repeater {
                model: list.subject ? list.subject.chapters : []
                Column {
                    width: parent.width
                    spacing: 8
                    topPadding: 8
                    readonly property var chapter: modelData
                    // the module's name stands over its first chapter, with how far the whole module is
                    Item {
                        readonly property var all: list.subject.chapters.filter(function (c) { return c.module === chapter.module })
                        visible: !!chapter.module_title && all[0].id === chapter.id
                        width: parent.width; height: 30
                        Label { anchors.bottom: parent.bottom; text: chapter.module_title || ""; size: 13; font.weight: Font.Bold; color: look.accent }
                        Muted { anchors.right: parent.right; anchors.bottom: parent.bottom; size: 12
                            text: parent.all.reduce(function (n, c) { return n + c.done }, 0) + " of " + parent.all.reduce(function (n, c) { return n + c.total }, 0) + " in this module" }
                    }
                    Item {
                        width: parent.width; height: 24
                        StudyTitle { st: look; size: 17; text: chapter.title }
                        Row {
                            anchors.right: parent.right; spacing: 6
                            Gl { visible: chapter.closed === true; size: 15; name: "lock"; color: Theme.text2 }
                            Muted { text: chapter.closed ? "Locked by your parent" : chapter.done + " of " + chapter.total; wrapMode: Text.NoWrap }
                        }
                    }
                    Bar { width: parent.width; fill: look.accent; value: chapter.total ? chapter.done / chapter.total : 0 }
                    Repeater {
                        model: chapter.topics
                        Column {
                            width: parent.width
                            spacing: 6
                            readonly property var t: modelData
                            Muted { visible: !t.direct; text: t.title; topPadding: 4; font.weight: Font.DemiBold }
                            Repeater {
                                model: app.things.filter(function (x) { return x.id === t.id })
                                StudyRow {
                                    st: look; type: modelData.type
                                    title: modelData.type === "check" ? modelData.title : modelData.note
                                    sub: modelData.type === "check" ? modelData.note : modelData.topic
                                    word: modelData.word; state_: modelData.state
                                    enabled: !modelData.locked
                                    onClicked: app.show(modelData)
                                }
                            }
                        }
                    }
                }
            }
        }

        // ---------- one class, note, checklist or practice ----------
        Scroll {
            id: one
            anchors.fill: parent
            visible: app.open !== null
            spacing: 12
            readonly property var t: app.open ? app.topic(app.open.topic) : null
            readonly property string type: app.open ? app.open.type : ""
            readonly property var check: t && type === "check" ? (t.checks.filter(function (k) { return k.id === app.open.check })[0] || null) : null

            StudyButton { st: look; quiet: true; small: true; label: "Back"; onClicked: app.open = null }
            StudyTitle { st: look; width: parent.width; text: one.check ? one.check.title : one.t ? one.t.title : "" }
            Muted { width: parent.width; text: one.type === "video" ? "Video class" : one.type === "note" ? "Note" : one.type === "check" ? "Offline study" : "Practice" }

            // class
            Rectangle {
                visible: one.type === "video" && !!one.t && !!one.t.video
                width: parent.width; height: Math.min(260, width * 0.42); radius: 20
                gradient: Gradient { GradientStop { position: 0; color: look.kind === "academic" ? "#1f3055" : look.hero1 } GradientStop { position: 1; color: look.kind === "academic" ? "#1f3055" : look.hero2 } }
                ClassDownload {
                    visible: !!one.t && !!one.t.video && one.t.video.link === true
                    anchors.centerIn: parent; width: parent.width - 48
                    topic: app.open ? app.open.topic : ""
                    busy: visible && one.t.video.busy === true; got: busy ? one.t.video.got : 0
                    error: visible ? one.t.video.error : ""
                    ink: "#ffffff"
                }
                Label {
                    visible: !!one.t && !!one.t.video && one.t.video.link !== true && one.t.video.locked === true && !one.t.video.done
                    anchors.centerIn: parent; width: parent.width - 48; horizontalAlignment: Text.AlignHCenter
                    text: "Downloaded. Finish the lessons before this one to watch it."; color: "#ffffff"
                }
                Tap {
                    visible: !(one.t && one.t.video && (one.t.video.link === true || (one.t.video.locked === true && !one.t.video.done)))
                    anchors.centerIn: parent; width: 64; height: 64; ringRadius: 32
                    enabled: M.playing === ""
                    onClicked: Theme.act("sys.class", {id: app.open.topic})
                    Rectangle { anchors.fill: parent; radius: 32; color: "#ffffff"; opacity: parent.hovered ? 0.34 : 0.22 }
                    Gl { anchors.centerIn: parent; size: 26; name: M.playing !== "" ? "pause" : "play"; color: "#ffffff" }
                }
            }
            Bar { visible: one.type === "video"; width: parent.width; fill: look.accent; value: one.t && one.t.video ? (one.t.video.done ? 1 : one.t.video.percent / 100) : 0 }
            Item {
                visible: one.type === "video"; width: parent.width; height: 20
                readonly property var v: one.t && one.t.video ? one.t.video : ({percent: 0, spent: 0, done: false})
                Muted { text: parent.v.done ? "Watched in full" : "Watched " + parent.v.percent + "%" }
                Muted { anchors.right: parent.right; text: "Time taken " + Theme.span(parent.v.spent) }
            }
            Muted { visible: one.type === "video" && !!one.t && !!one.t.video && !one.t.video.done; width: parent.width; text: "XP comes when you have watched the whole class. Parts you skip over do not count." }

            // note
            Rectangle {
                visible: one.type === "note" && !!one.t && !!one.t.note
                width: parent.width; height: words.height + 40; radius: 20; color: look.card
                Label { id: words; x: 22; y: 20; width: parent.width - 44; text: one.t && one.t.note ? one.t.note.text : ""; wrapMode: Text.Wrap; lineHeight: 1.5 }
            }
            StudyButton {
                st: look
                visible: one.type === "note" && !!one.t && !!one.t.note && !one.t.note.read
                label: "Mark as read"
                onClicked: Theme.act("note_read", {id: app.open.topic}, function (r) { if (r.gained) sh.note("+" + r.gained + " XP") })
            }
            Muted { visible: one.type === "note" && !!one.t && !!one.t.note && one.t.note.read; text: "Read" }

            // checklist
            Muted { visible: !!one.check && one.check.state === "back"; width: parent.width; color: Theme.lesson; text: "Your parent sent this back. Do it again, then send it." }
            Repeater {
                model: one.check ? one.check.steps : []
                Tap {
                    width: parent.width; height: Math.max(52, step.height + 26); ringRadius: 16
                    readonly property bool ticked: !!one.check && (one.check.state === "approved" || !!one.check.ticks[index])
                    enabled: !!one.check && one.check.state !== "waiting" && one.check.state !== "approved"
                    onClicked: Theme.act("check_tick", {id: one.check.id, step: index, on: !ticked})
                    Rectangle { anchors.fill: parent; radius: 16; color: look.card }
                    Rectangle {
                        x: 14; anchors.verticalCenter: parent.verticalCenter
                        width: 26; height: 26; radius: 13
                        color: parent.ticked ? look.accent : "transparent"
                        border.width: parent.ticked ? 0 : 2; border.color: Theme.line2
                        Gl { anchors.centerIn: parent; size: 14; name: "check"; color: look.ink; visible: parent.parent.ticked }
                    }
                    Label { id: step; x: 52; width: parent.width - 66; anchors.verticalCenter: parent.verticalCenter; text: modelData; wrapMode: Text.Wrap }
                }
            }
            StudyButton {
                st: look
                visible: !!one.check && one.check.state !== "waiting" && one.check.state !== "approved"
                enabled: !!one.check && one.check.steps.every(function (s, i) { return !!one.check.ticks[i] })
                label: "Ask parent to approve"
                onClicked: Theme.act("check_send", {id: one.check.id}, function () { sh.note("Sent to your parent") })
            }
            Muted {
                visible: !!one.check
                width: parent.width
                color: one.check && one.check.state === "waiting" ? look.wait : one.check && one.check.state === "approved" ? look.good : Theme.text2
                text: !one.check ? "" : one.check.state === "waiting" ? "Sent. Your " + one.check.xp + " XP arrives when a parent approves." : one.check.state === "approved" ? "Approved by your parent. " + one.check.xp + " XP added." : "+" + one.check.xp + " XP after a parent approves."
            }

            // practice
            StudyQuiz { id: quiz; st: look; visible: one.type === "practice"; width: parent.width }
        }

        // ---------- exams ----------
        Scroll {
            anchors.fill: parent
            visible: app.view === "exams" && !app.exam && !app.open
            StudyTitle { st: look; text: "Exams" }
            Muted { width: parent.width; text: app.exams.length ? "Up to 30 XP each, and 2 silver coins at 80% or more on the first try." : "No exams yet." }
            Repeater {
                model: app.exams
                StudyRow {
                    st: look; type: "exam"; title: modelData.title
                    sub: modelData.subject + " · " + modelData.total + " questions" + (modelData.minutes ? " · " + modelData.minutes + " min" : "")
                    word: modelData.running ? "Carry on" : modelData.best < 0 ? "Start" : modelData.best + " of " + modelData.total
                    state_: modelData.best >= 0 && !modelData.running ? "done" : ""
                    enabled: modelData.running || modelData.left > 0
                    onClicked: app.sit(modelData.id)
                }
            }
        }
        Exam {
            id: paper
            anchors.fill: parent
            visible: app.view === "exams" && app.exam !== ""
            onBack: app.exam = ""
        }

        // ---------- progress ----------
        Scroll {
            anchors.fill: parent
            visible: app.view === "progress" && !app.open
            spacing: 14
            StudyTitle { st: look; text: "Progress" }
            Muted { text: "Level " + app.info.level + ", " + (app.info.need - app.info.into) + " XP to level " + (app.info.level + 1) }
            Bar { width: parent.width; fill: look.accent; value: app.info.into / app.info.need }
            StudyTitle { st: look; size: 17; text: "XP this week" }
            Rectangle {
                id: week
                width: parent.width; height: 130; radius: 18; color: look.card
                readonly property int most: Math.max.apply(null, app.info.week.concat([1]))
                Row {
                    x: 16; y: 12; width: parent.width - 32; height: parent.height - 20
                    Repeater {
                        model: app.info.week
                        Item {
                            width: parent.width / 7; height: parent.height
                            Rectangle { anchors.horizontalCenter: parent.horizontalCenter; anchors.bottom: day.top; anchors.bottomMargin: 6; width: Math.min(34, parent.width - 8); height: Math.max(3, (parent.height - 24) * modelData / week.most); radius: 6; color: modelData ? look.accent : Theme.line }
                            Muted { id: day; anchors.horizontalCenter: parent.horizontalCenter; anchors.bottom: parent.bottom; size: 11; text: Theme.date(M.now - (6 - index) * 86400, "ddd") }
                        }
                    }
                }
            }
            StudyTitle { st: look; size: 17; text: "By curriculum" }
            Repeater {
                model: app.info.subjects
                Rectangle {
                    width: parent.width; height: 62; radius: 16; color: look.card
                    readonly property int done: modelData.chapters.reduce(function (n, c) { return n + c.done }, 0)
                    readonly property int total: modelData.chapters.reduce(function (n, c) { return n + c.total }, 0)
                    Label { x: 16; y: 11; text: modelData.title; font.weight: Font.DemiBold }
                    Muted { anchors.right: parent.right; anchors.rightMargin: 16; y: 12; text: parent.done + " of " + parent.total + " done"; size: 12 }
                    Bar { x: 16; y: 42; width: parent.width - 32; fill: look.accent; value: parent.total ? parent.done / parent.total : 0 }
                }
            }
        }
    }
}
