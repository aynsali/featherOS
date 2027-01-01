// The learning apps: Academic, Ilm, Build, English, Arabic and Typing. One home for each, curriculum covers, a
// path through units and lessons, and a full-screen lesson one step at a time. Everything shown comes from the
// rules service, which keeps the score.
import QtQuick
import FeatherUI 1.0

Item {
    id: app
    property string kind: "academic"
    property string page: "learn"       // learn, exams, progress
    property string course: ""          // the curriculum that is open, by id
    property string exam: ""

    readonly property string name: ({academic: "Academic", ilm: "Ilm", build: "Build", english: "English", arabic: "Arabic", typing: "Typing"})[kind] || "App"
    readonly property var looks: ({academic: [255, "cap"], ilm: [178, "moon"], build: [62, "build"], english: [352, "book"], arabic: [152, "book"], typing: [228, "keyboard"]})
    readonly property int hue: (looks[kind] || [260, "book"])[0]
    readonly property color tint: Theme.ok(Theme.light ? 0.52 : 0.78, 0.13, oklchHue)
    readonly property color tintInk: Theme.light ? "#ffffff" : Theme.ok(0.22, 0.08, oklchHue)
    readonly property real oklchHue: ({255: 262, 178: 185, 292: 303, 352: 8, 152: 155, 228: 278})[hue] || 270

    // rebuilt only when something in it really changed, so scrolling and typing are never disturbed
    readonly property string text_: JSON.stringify((S.learn || {})[kind] || null)
    readonly property var info: JSON.parse(text_) || ({subjects: [], xp: 0, level: 1, into: 0, need: 150, count: 0, week: [0, 0, 0, 0, 0, 0, 0], streak: 0})
    readonly property var exams: ["academic", "ilm", "build"].indexOf(kind) < 0 ? [] : (S.exams || []).filter(function (e) { return (e.kind === "deeni" ? "ilm" : e.kind === "extra" ? "build" : "academic") === app.kind })

    // every single thing to do, in order
    function thingsOf(t, subject, chapter, closed) {
        var out = []
        function add(o) {
            var row = {type: "", check: "", title: t.direct ? chapter.title : t.title, topic: t.id, subject: subject.title, chapter: chapter.title, done: false, locked: false, state: "", word: "", note: "", revised: 0}
            for (var k in o) row[k] = o[k]
            if (closed && !row.done) { row.locked = true; row.word = "Locked" }
            out.push(row)
        }
        if (t.video) add({type: "video", note: "Video class", revised: t.video.revised || 0, done: t.video.done, locked: t.video.locked && !t.video.done, word: t.video.done ? "Watched" : t.video.locked ? "Locked" : t.video.link ? "Download" : t.video.percent > 0 ? t.video.percent + "% watched" : "+15 XP"})
        if (t.note) add({type: "note", note: "Note", revised: t.note.revised || 0, done: t.note.read, state: t.note.read ? "" : t.note.waiting ? "waiting" : t.note.back ? "back" : "",
            word: t.note.read ? "Read" : t.note.waiting ? "Waiting for your parent" : t.note.back ? "Try again" : "+10 XP"})
        if (t.practice) add({type: "practice", note: "Practice", revised: t.practice.revised || 0, done: t.practice.done, locked: t.practice.locked, stars: t.practice.stars, word: t.practice.done ? t.practice.stars + " of 3 stars" : t.practice.locked ? "Locked" : "+" + t.practice.xp + " XP"})
        ;(t.checks || []).forEach(function (k) {
            add({type: "check", check: k.id, title: k.title, note: "Offline study", revised: k.revised || 0, done: k.state === "approved", state: k.state === "approved" ? "" : k.state,
                word: k.state === "approved" ? "Done" : k.state === "waiting" ? "Waiting for your parent" : k.state === "back" ? "Try again" : k.approve === false ? "No XP" : "+" + k.xp + " XP"})
        })
        return out
    }
    readonly property var courses: info.subjects.map(function (s) {
        var chapters = s.chapters.map(function (c, i) {
            var things = []
            c.topics.forEach(function (t) { things = things.concat(app.thingsOf(t, s, c, c.closed)) })
            return {title: c.title, module: c.module_title || "", closed: !!c.closed, things: things, done: c.done, total: c.total, key: s.id + "/" + i}
        })
        var done = 0, total = 0, next = null
        chapters.forEach(function (c) {
            done += c.done; total += c.total
            if (!next) next = c.things.filter(function (x) { return !x.done && !x.locked && x.state !== "waiting" })[0] || null
        })
        if (s.builtin) { done = s.complete; total = chapters.length }
        return {id: s.id, title: s.title, chapters: chapters, done: done, total: total, next: next, closed: chapters.length > 0 && chapters.every(function (c) { return c.closed })}
    })
    readonly property bool single: courses.length === 1 && ["english", "arabic", "typing"].indexOf(kind) >= 0
    // Academic with a school curriculum has its own shelf of subjects
    readonly property bool school: kind === "academic" && info.subjects.some(function (s) { return !!s.builtin })
    readonly property int depth: course !== "" && !single ? 1 : school ? shelfLoader.item ? shelfLoader.item.depth : 0 : 0
    function back() { if (course !== "" && !single) course = ""; else if (shelfLoader.item) shelfLoader.item.back() }
    readonly property var shown: single ? courses[0] : courses.filter(function (c) { return c.id === app.course })[0] || null
    readonly property var next: {
        if (shown && shown.next) return shown.next
        for (var i = 0; i < courses.length; i++) if (courses[i].next) return courses[i].next
        return null
    }
    function startExam(id) { page = "exams"; exam = id; paper.start(id) }
    function hueOf(i) { return (hue + Math.max(0, i) * 47) % 360 }
    function courseOf(thing) { return courses.filter(function (c) { return thing && c.title === thing.subject })[0] || null }
    function all() { var out = []; courses.forEach(function (c) { c.chapters.forEach(function (h) { out = out.concat(h.things) }) }); return out }
    function find(topic, type, check) { return all().filter(function (x) { return x.topic === topic && (!type || x.type === type) && (!check || x.check === check) })[0] || null }
    function begin(thing) { if (thing && !thing.locked) player.open(thing) }
    // the next thing to do after one, for "Keep going"
    function after(thing) {
        var list = all(), at = -1
        for (var i = 0; i < list.length; i++) if (list[i].topic === thing.topic && list[i].type === thing.type && list[i].check === thing.check) at = i
        for (var j = at + 1; j < list.length; j++) if (!list[j].done && !list[j].locked && list[j].state !== "waiting" && list[j].subject === thing.subject) return list[j]
        return null
    }
    property string wanted: ""          // a chapter asked for before the shelf was there
    function openWanted() {
        if (!wanted || !shelfLoader.item) return
        info.subjects.forEach(function (s) { s.chapters.forEach(function (c) { if (c.id === app.wanted) shelfLoader.item.open(s.id, c.id) }) })
        wanted = ""
    }
    function openArg(a) {
        if (a.indexOf("exam:") === 0) { page = "exams"; exam = a.slice(5); paper.start(exam); return }
        if (school && a.indexOf("chapter:") === 0) { wanted = a.slice(8); openWanted(); return }
        var thing = all().filter(function (x) { return x.topic === a && !x.done })[0] || find(a)
        if (thing) { course = (courseOf(thing) || {id: ""}).id; begin(thing) }
    }
    function icon(type) { return type === "video" ? "video" : type === "note" ? "doc" : type === "check" ? "checklist" : type === "exam" ? "cap" : "star" }
    // what kind of step it is, then where it stands: one topic can have a class, a note and practice
    function under(x) {
        var kind = x.type === "video" ? "Class" : x.type === "note" ? "Note" : x.type === "check" ? "Offline" : "Practice"
        var state = x.done && x.type === "practice" ? "★".repeat(x.stars || 0) : x.done ? (x.type === "video" ? "watched" : x.type === "note" ? "read" : "done") : x.word
        var line = x.done && x.type === "practice" ? kind + " " + state : kind + " · " + (x.state === "waiting" ? "waiting" : state)
        return !x.done ? line : x.revised >= 2 ? line + " · Gold" : x.revised > 0 ? line + " · 1 of 2 revisions" : line
    }
    function greeting() { var h = new Date(M.now * 1000).getHours(); return h < 12 ? "Good morning" : h < 17 ? "Good afternoon" : "Good evening" }

    // ---------- the top bar ----------
    Item {
        id: bar
        z: 2    // its button names show over the panel
        width: parent.width; height: 56
        IconBtn { visible: app.page === "learn" && app.depth > 0; x: 10; anchors.verticalCenter: parent.verticalCenter; icon: "back"; name: "Back"; onClicked: app.back() }
        Row {
            x: app.page === "learn" && app.depth > 0 ? 58 : 16
            anchors.verticalCenter: parent.verticalCenter
            spacing: 4
            Repeater {
                model: [["learn", "Learn", "home"], ["exams", "Exams", "cap"], ["progress", "Progress", "chart"]].filter(function (p) { return p[0] !== "exams" || ["academic", "ilm", "build"].indexOf(app.kind) >= 0 })
                Tap {
                    width: word.implicitWidth + 56; height: 38; ringRadius: 19
                    Accessible.name: modelData[1]
                    onClicked: { app.page = modelData[0]; app.exam = "" }
                    Rectangle { anchors.fill: parent; radius: 19; color: app.page === modelData[0] ? Theme.sel : parent.hovered ? Theme.tint(Theme.text, 0.07) : "transparent" }
                    Gl { x: 16; anchors.verticalCenter: parent.verticalCenter; size: 17; name: modelData[2]; color: app.page === modelData[0] ? Theme.text : Theme.text2 }
                    Label { id: word; x: 40; anchors.verticalCenter: parent.verticalCenter; text: modelData[1]; size: 13; font.weight: Font.Medium; color: app.page === modelData[0] ? Theme.text : Theme.text2 }
                }
            }
        }
        Row {
            anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter
            spacing: 8
            Repeater {
                // this app's own streak, XP and level; the home screen shows the overall ones
                model: [["flame", app.name + " streak " + app.info.streak, Theme.streak], ["star", app.info.xp + " XP", app.tint], ["trophy", app.name + " level " + app.info.level, Theme.text]]
                Rectangle {
                    height: 34; width: chip.implicitWidth + 24; radius: 17; color: Theme.s3
                    Row { id: chip; anchors.centerIn: parent; spacing: 6
                        Gl { anchors.verticalCenter: parent.verticalCenter; size: 16; name: modelData[0]; color: modelData[2] }
                        Label { anchors.verticalCenter: parent.verticalCenter; text: modelData[1]; size: 12; font.weight: Font.Medium }
                    }
                }
            }
        }
    }

    Rectangle {
        id: panel
        x: 8; y: bar.height; width: parent.width - 16; height: parent.height - y - 8
        radius: 20; color: Theme.s2

        // ---------- home: what comes next, and the curriculums ----------
        Scroll {
            id: home
            anchors.fill: parent; anchors.margins: 16; anchors.bottomMargin: 0
            visible: app.page === "learn" && app.shown === null && !app.school
            spacing: 12
            Loader { width: parent.width; sourceComponent: hero; active: home.visible }
            Label { visible: app.courses.length > 0; text: "Your curriculums"; size: 16; font.weight: Font.Medium }
            Flow {
                width: parent.width
                spacing: 14
                Repeater {
                    model: app.courses
                    Tap {
                        readonly property int per: Math.max(1, Math.floor((home.width - 14) / 250))
                        width: Math.floor((home.width - 14 - (per - 1) * 14) / per); height: 186; ringRadius: 20
                        Accessible.name: modelData.title
                        onClicked: app.course = modelData.id
                        Rectangle { anchors.fill: parent; radius: 20; color: parent.hovered ? Theme.tint(Theme.text, 0.12) : Theme.s3 }
                        Cover { x: 6; y: 6; width: parent.width - 12; height: 104; corner: 16; hue: app.hueOf(index); topic: modelData.title; group: app.kind; icon: modelData.closed ? "lock" : "" }
                        Label { x: 16; y: 117; width: parent.width - 32; text: modelData.title; size: 15; font.weight: Font.Medium; elide: Text.ElideRight }
                        Muted { x: 16; y: 138; width: parent.width - 32; size: 12; maximumLineCount: 1; elide: Text.ElideRight
                            text: modelData.closed ? "Locked by your parent" : modelData.total === 0 ? "No lessons yet" : modelData.done === modelData.total ? "All done" : modelData.done + " of " + modelData.total + " done" }
                        Rectangle { x: 16; y: 165; width: parent.width - 32; height: 6; radius: 3; color: Theme.line2
                            Rectangle { width: modelData.total ? Math.max(6, parent.width * modelData.done / modelData.total) : 0; height: 6; radius: 3; color: app.tint; visible: modelData.done > 0 } }
                    }
                }
            }
            Loader { width: parent.width - 14; sourceComponent: lately; active: home.visible && app.courses.length > 0 }
            Column {
                visible: app.courses.length === 0
                width: parent.width; spacing: 10; topPadding: 30
                Art { anchors.horizontalCenter: parent.horizontalCenter; size: 76; source: Theme.img("app", app.kind) }
                Muted { anchors.horizontalCenter: parent.horizontalCenter; text: "Nothing here yet. Your parent adds lessons from the dashboard." }
            }
        }

        Loader {
            id: shelfLoader
            anchors.fill: parent
            active: app.school
            visible: app.page === "learn" && app.shown === null
            source: "School.qml"
            onLoaded: { item.host = app; app.openWanted() }
        }

        // ---------- one curriculum: its road ----------
        // the units down the side, when the window is wide enough to spare the room
        readonly property bool wide: width >= 860 && app.page === "learn" && app.shown !== null
        Scroll {
            id: units
            visible: panel.wide
            x: 12; y: 12; width: 270; height: parent.height - 12
            spacing: 6
            Label { x: 8; text: "Units"; size: 13; font.weight: Font.DemiBold; color: Theme.text2 }
            Repeater {
                model: app.shown ? app.shown.chapters : []
                Tap {
                    width: 256; height: 64; ringRadius: 18
                    readonly property bool now: road.unit === index
                    Accessible.name: modelData.title + ", " + modelData.done + " of " + modelData.total + " done"
                    onClicked: road.jump(index)
                    Rectangle { anchors.fill: parent; radius: 18; color: parent.now ? Theme.sel : parent.hovered ? Theme.s3 : "transparent" }
                    Badge { x: 8; anchors.verticalCenter: parent.verticalCenter; size: 48; number: index + 1; hue: app.hueOf(app.courses.indexOf(app.shown)); tint: app.tint; shut: modelData.closed; value: modelData.total ? modelData.done / modelData.total : 0 }
                    Column {
                        x: 66; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 76; spacing: 3
                        Label { width: parent.width; text: modelData.title; size: 13; font.weight: Font.DemiBold; elide: Text.ElideRight }
                        Muted { width: parent.width; size: 11; text: modelData.closed ? "Locked" : modelData.done + " of " + modelData.total + " done"; elide: Text.ElideRight; maximumLineCount: 1 }
                    }
                }
            }
        }
        Road {
            id: road
            host: app
            anchors.fill: parent; anchors.leftMargin: panel.wide ? 290 : 8; anchors.rightMargin: 8; anchors.topMargin: 8
            visible: app.page === "learn" && app.shown !== null
        }

        // ---------- exams ----------
        Scroll {
            anchors.fill: parent; anchors.margins: 16
            visible: app.page === "exams" && app.exam === ""
            spacing: 10
            Muted { width: parent.width; text: app.exams.length ? "Up to 30 XP each, and 2 silver coins for 80% or more on the first try." : "No exams yet. Your parent writes them on the dashboard." }
            Repeater {
                model: app.exams
                Tap {
                    width: parent.width - 14; height: 72; ringRadius: 20
                    enabled: modelData.running || modelData.left > 0
                    Accessible.name: modelData.title
                    onClicked: { app.exam = modelData.id; paper.start(modelData.id) }
                    Rectangle { anchors.fill: parent; radius: 20; color: parent.hovered && parent.enabled ? Theme.sel : Theme.s3 }
                    Rectangle { x: 14; anchors.verticalCenter: parent.verticalCenter; width: 44; height: 44; radius: 14; color: app.tint; Gl { anchors.centerIn: parent; size: 22; name: "cap"; color: app.tintInk } }
                    Column { x: 72; anchors.verticalCenter: parent.verticalCenter; spacing: 3
                        Label { text: modelData.title; size: 14; font.weight: Font.Medium }
                        Muted { size: 12; text: modelData.subject + " · " + modelData.total + " questions" + (modelData.minutes ? " · " + modelData.minutes + " min" : "") } }
                    Label { anchors.right: parent.right; anchors.rightMargin: 18; anchors.verticalCenter: parent.verticalCenter; size: 13; font.weight: Font.Medium; color: app.tint
                        text: modelData.running ? "Carry on" : modelData.best < 0 ? "Start" : "Best " + modelData.best + " of " + modelData.total }
                }
            }
        }
        Exam { id: paper; anchors.fill: parent; anchors.margins: 20; visible: app.page === "exams" && app.exam !== ""; onBack: app.exam = "" }

        // ---------- progress ----------
        Scroll {
            id: progress
            anchors.fill: parent; anchors.margins: 16; anchors.bottomMargin: 0
            visible: app.page === "progress"
            spacing: 14
            Row {
                spacing: 14
                Repeater {
                    model: [["Level " + app.info.level, (app.info.need - app.info.into) + " XP to the next", app.info.into / Math.max(1, app.info.need), "trophy"],
                        [app.info.streak + (app.info.streak === 1 ? " day" : " days"), "in a row, in this app", Math.min(1, app.info.streak / 7), "flame"],
                        [app.info.count + "", "things finished", (function () { var d = 0, t = 0; app.courses.forEach(function (c) { d += c.done; t += c.total }); return t ? d / t : 0 })(), "check"]]
                    Rectangle {
                        width: (progress.width - 42) / 3; height: 108; radius: 20; color: Theme.s3
                        StepRing { x: 16; anchors.verticalCenter: parent.verticalCenter; width: 62; height: 62; tint: index === 1 ? Theme.streak : app.tint; value: modelData[2] }
                        Gl { x: 36; anchors.verticalCenter: parent.verticalCenter; size: 22; name: modelData[3]; color: Theme.text }
                        Column { x: 92; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 100; spacing: 3
                            Label { text: modelData[0]; size: 18; font.weight: Font.Medium }
                            Muted { width: parent.width; text: modelData[1]; size: 11 } }
                    }
                }
            }
            Rectangle {
                width: progress.width - 14; height: 170; radius: 20; color: Theme.s3
                Label { x: 18; y: 14; text: "XP this week"; size: 14; font.weight: Font.Medium }
                Row {
                    x: 18; y: 44; width: parent.width - 36; height: parent.height - 54
                    Repeater {
                        model: app.info.week
                        Item {
                            width: parent.width / 7; height: parent.height
                            readonly property int most: Math.max.apply(null, app.info.week.concat([1]))
                            Rectangle { anchors.horizontalCenter: parent.horizontalCenter; anchors.bottom: day.top; anchors.bottomMargin: 6; width: 26; height: Math.max(6, (parent.height - 26) * modelData / parent.most); radius: 13; color: modelData ? app.tint : Theme.line2 }
                            Muted { id: day; anchors.horizontalCenter: parent.horizontalCenter; anchors.bottom: parent.bottom; size: 11; text: Theme.date(M.now - (6 - index) * 86400, "ddd") }
                        }
                    }
                }
            }
            Section {
                width: progress.width - 14
                title: "By curriculum"
                Repeater {
                    model: app.courses
                    SettingRow {
                        title: modelData.title; sub: modelData.done + " of " + modelData.total + " done"; last: index === app.courses.length - 1
                        StepRing { width: 40; height: 40; line: 5; tint: app.tint; value: modelData.total ? modelData.done / modelData.total : 0 }
                    }
                }
            }
        }
    }

    // the units closest to being finished
    readonly property var nearly: {
        var out = []
        courses.forEach(function (c, i) { c.chapters.forEach(function (h) { if (!h.closed && h.total > 0 && h.done < h.total) out.push({course: c.id, index: i, subject: c.title, title: h.title, done: h.done, total: h.total}) }) })
        out.sort(function (a, b) { return b.done / b.total - a.done / a.total })
        return out.slice(0, 2)
    }
    readonly property var goals: (S.goals || []).filter(function (g) { return g.status === "open" && app.courses.some(function (c) { return g.what.indexOf(c.title) >= 0 }) }).slice(0, 2)
    Component {
        id: lately
        Row {
            spacing: 14
            Rectangle {
                width: (parent.width - 14) / 2; height: 132; radius: 20; color: Theme.s3
                readonly property int most: Math.max.apply(null, app.info.week.concat([1]))
                Label { x: 18; y: 14; text: "This week"; size: 14; font.weight: Font.Medium }
                Muted { anchors.right: parent.right; anchors.rightMargin: 18; y: 16; size: 12; text: app.info.week.reduce(function (a, b) { return a + b }, 0) + " XP" }
                Row {
                    x: 18; y: 38; width: parent.width - 36; height: parent.height - 46
                    Repeater {
                        model: app.info.week
                        Item {
                            width: parent.width / 7; height: parent.height
                            Rectangle { anchors.horizontalCenter: parent.horizontalCenter; anchors.bottom: d.top; anchors.bottomMargin: 6; width: 20; radius: 10
                                height: Math.max(6, (parent.height - 24) * modelData / parent.parent.parent.most); color: modelData ? app.tint : Theme.line2 }
                            Muted { id: d; anchors.horizontalCenter: parent.horizontalCenter; anchors.bottom: parent.bottom; size: 10; text: Theme.date(M.now - (6 - index) * 86400, "ddd") }
                        }
                    }
                }
            }
            Rectangle {
                width: (parent.width - 14) / 2; height: 132; radius: 20; color: Theme.s3
                Label { x: 18; y: 14; text: app.goals.length ? "Goals from your parent" : "Nearly there"; size: 14; font.weight: Font.Medium }
                Muted { visible: !app.goals.length && !app.nearly.length; x: 18; y: 46; text: "Every unit here is finished." }
                Column {
                    x: 8; y: 36; width: parent.width - 16; spacing: 0
                    Repeater {
                        model: app.goals.length ? app.goals : app.nearly
                        Tap {
                            width: parent.width; height: 45; ringRadius: 14
                            readonly property bool goal: app.goals.length > 0
                            readonly property real part: goal ? modelData.have / Math.max(1, modelData.need) : modelData.done / modelData.total
                            Accessible.name: modelData.title
                            enabled: !goal
                            onClicked: app.course = modelData.course
                            Rectangle { anchors.fill: parent; radius: 14; color: parent.hovered && parent.enabled ? Theme.sel : "transparent" }
                            StepRing { x: 8; anchors.verticalCenter: parent.verticalCenter; width: 32; height: 32; line: 4; tint: app.tint; value: parent.part }
                            Column { x: 56; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 66; spacing: 3
                                Label { width: parent.width; text: modelData.title; size: 13; elide: Text.ElideRight }
                                Muted { width: parent.width; size: 11; elide: Text.ElideRight; maximumLineCount: 1
                                    text: parent.parent.goal ? modelData.what + " · " + modelData.reward + " · " + (modelData.days_left > 0 ? modelData.days_left + " days left" : "last day") : modelData.subject + " · " + (modelData.total - modelData.done) + " to go" }
                            }
                        }
                    }
                }
            }
        }
    }

    // a scrolling page ends softly at the panel's rounded edge
    component Soft: Rectangle {
        property Flickable over
        x: panel.x; y: panel.y + panel.height - height
        width: panel.width; height: 34; radius: 20
        visible: over.visible && !over.atYEnd
        gradient: Gradient {
            GradientStop { position: 0; color: Qt.rgba(Theme.s2.r, Theme.s2.g, Theme.s2.b, 0) }
            GradientStop { position: 1; color: Theme.s2 }
        }
    }
    component SoftTop: Rectangle {
        property Flickable over
        x: panel.x; y: panel.y
        width: panel.width; height: 34; radius: 20
        visible: over.visible && !over.atYBeginning
        gradient: Gradient {
            GradientStop { position: 0; color: Theme.s2 }
            GradientStop { position: 1; color: Qt.rgba(Theme.s2.r, Theme.s2.g, Theme.s2.b, 0) }
        }
    }
    SoftTop { over: home }
    SoftTop { over: road }
    SoftTop { over: progress }
    Soft { over: home }
    Soft { over: road }
    Soft { over: progress }

    Component {
        id: hero
        // the next thing to do, on the colours of its curriculum's picture so the two read as one
        Rectangle {
            readonly property var thing: app.next
            readonly property var c: app.courseOf(thing)
            readonly property int shade: c ? app.hueOf(app.courses.indexOf(c)) : app.hue
            height: Math.max(146, words.height + (thing ? 82 : 28)); radius: 24
            color: Qt.hsla(shade / 360, 0.59, 0.36, 1)
            Cover { anchors.right: parent.right; width: Math.round(parent.width * 0.56); height: parent.height; corner: 24; fade: true; group: app.kind
                hue: parent.shade; topic: parent.thing ? parent.thing.subject : app.kind }
            Column {
                id: words
                x: 22; y: 14; width: parent.width * 0.55 - 30; spacing: 4
                Label { text: thing ? "Up next" : app.greeting(); size: 12; font.weight: Font.DemiBold; color: "#ffffff"; opacity: 0.8 }
                Label { width: parent.width; text: thing ? thing.title : app.courses.length ? "Everything is done for now" : "Waiting for your first lesson"; size: 22; elide: Text.ElideRight; color: "#ffffff" }
                Label { width: parent.width; size: 12; elide: Text.ElideRight; color: "#ffffff"; opacity: 0.82; text: thing ? thing.subject + " · " + thing.chapter + " · " + thing.note : "New lessons appear here." }
            }
            Tap {
                visible: !!thing
                x: 22; anchors.bottom: parent.bottom; anchors.bottomMargin: 14
                width: go.implicitWidth + 62; height: 40; ringRadius: 20
                Accessible.name: go.text
                onClicked: app.begin(thing)
                Rectangle { anchors.fill: parent; radius: 20; color: "#ffffff"; opacity: parent.hovered ? 0.9 : 1 }
                Gl { x: 18; anchors.verticalCenter: parent.verticalCenter; size: 15; name: "play"; color: "#1d1533" }
                Label { id: go; x: 40; anchors.verticalCenter: parent.verticalCenter; text: thing && thing.type === "video" ? "Watch class" : "Start"; size: 14; font.weight: Font.Medium; color: "#1d1533" }
            }
        }
    }

    Player { id: player; anchors.fill: parent; host: app }
}
