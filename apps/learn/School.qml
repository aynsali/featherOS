// Academic with a school curriculum: a shelf of subjects, each subject's chapters on a winding path, and each
// chapter's tutorials. A chapter counts when everything on it is done; an empty one is studied from the book.
import QtQuick
import FeatherUI 1.0

Item {
    id: school
    property var host                 // the learning app
    property string subjectId: ""
    property string chapterId: ""
    readonly property var subjects: host.info.subjects.filter(function (s) { return !!s.builtin })
    readonly property var others: host.courses.filter(function (c) { return !host.info.subjects.some(function (s) { return s.id === c.id && s.builtin }) })
    readonly property var subject: subjects.filter(function (s) { return s.id === school.subjectId })[0] || null
    readonly property var chapter: subject ? subject.chapters.filter(function (c) { return c.id === school.chapterId })[0] || null : null
    readonly property int depth: chapter ? 2 : subject ? 1 : 0
    readonly property int chapters: subjects.reduce(function (n, s) { return n + s.chapters.length }, 0)
    readonly property int complete: subjects.reduce(function (n, s) { return n + (s.complete || 0) }, 0)

    function back() { if (chapterId !== "") chapterId = ""; else subjectId = "" }
    function open(sid, cid) {
        subjectId = sid
        chapterId = cid || ""
        if (cid) Theme.act("chapter_open", {chapter: cid})
    }
    function openChapter(cid) { open(subjectId, cid) }
    function hue(s) {
        var table = {"Physics": 208, "Chemistry": 20, "Biology": 122, "Mathematics": 180, "Higher Mathematics": 44, "Information and Communication Technology": 195,
            "Bangla 1st Paper": 346, "Bangla 2nd Paper": 6, "English 1st Paper": 32, "English 2nd Paper": 160, "Bangladesh and Global Studies": 90,
            "Islamic Education": 146, "Physical Education, Health Science and Sports": 14, "Career Education": 200}
        return table[s ? s.title : ""] || 205
    }
    function shortName(s) { return s.title === "Information and Communication Technology" ? "ICT" : s.title.indexOf("Physical Education") === 0 ? "Physical Education" : s.title }
    function tintOf(s) { return Theme.ok(Theme.light ? 0.52 : 0.78, 0.13, (hue(s) + 20) % 360) }
    function group(s) { return /^(Bangla |English )/.test(s.title) ? 1 : s.type === "science-group" || s.title === "Mathematics" ? 0 : 2 }
    function number(c) { return "Chapter " + (c.number || 1) }
    function partName(s, c) { var p = (s.parts || []).filter(function (x) { return x.id === c.part })[0]; return p ? p.title : "" }
    function partBangla(s, c) { var p = (s.parts || []).filter(function (x) { return x.id === c.part })[0]; return p ? p.title_bn : "" }
    function state(c) {
        if (c.closed) return "Locked by your parent"
        if (c.complete) return c.gold ? "Gold" : (c.total ? "Complete" : "Studied from the book") + (c.revised > 0 ? " · 1 of 2 revisions" : "")
        if (c.studied === "waiting") return "Waiting for your parent"
        if (c.studied === "back" && !c.total) return "Study it once more"
        if (!c.total) return "Study from your book"
        return c.done + " of " + c.total + " tutorials done"
    }
    function nextIn(s, after) {
        if (!s) return null
        var at = 0
        for (var i = 0; i < s.chapters.length; i++) if (s.chapters[i].id === after) at = i
        for (var j = 0; j < s.chapters.length; j++) {
            var c = s.chapters[(at + j) % s.chapters.length]
            if (!c.complete && !c.closed && c.studied !== "waiting") return c
        }
        return null
    }
    // where to carry on: the chapter opened last, or the one after it; before anything, the first with a tutorial
    readonly property var resume: {
        var opened = host.info.opened || "", i, s, c
        for (i = 0; i < subjects.length; i++)
            if (subjects[i].chapters.some(function (x) { return x.id === opened })) {
                c = nextIn(subjects[i], opened)
                if (c) return {subject: subjects[i], chapter: c, started: true}
            }
        for (i = 0; i < subjects.length; i++) {
            c = subjects[i].chapters.filter(function (x) { return x.total > 0 && !x.complete && !x.closed })[0]
            if (c) return {subject: subjects[i], chapter: c, started: false}
        }
        s = subjects.filter(function (x) { return x.title === "Physics" })[0] || subjects[0]
        c = nextIn(s, "")
        return c ? {subject: s, chapter: c, started: false} : null
    }

    component SubjectBar: Rectangle {
        property real part: 0
        property color tint: Theme.accent
        height: 8; radius: 4; color: Theme.line2
        Rectangle { visible: parent.part > 0; width: Math.max(8, parent.width * parent.part); height: parent.height; radius: 4; color: parent.tint }
    }

    // ---------- the shelf of subjects ----------
    Scroll {
        id: shelf
        anchors.fill: parent; anchors.margins: 16; anchors.bottomMargin: 0
        visible: school.depth === 0
        spacing: 14
        Item {
            // as tall as the card on the right needs: Bangla titles are taller than English ones
            width: shelf.width - 14; height: Math.max(156, carry.height + 28)
            Rectangle {   // the whole year at a glance
                width: parent.width * 0.38 - 7; height: parent.height; radius: 24; color: Theme.s3
                Label { x: 22; y: 18; text: "Class 9-10 Science"; size: 20; font.weight: Font.DemiBold }
                Muted { x: 22; y: 46; text: "Bangla version"; size: 12 }
                Label { x: 22; y: 76; text: school.complete; size: 34; font.weight: Font.Bold; color: Reward.done.bar }
                Muted { x: 30 + Math.ceil(school.complete < 10 ? 20 : school.complete < 100 ? 40 : 60); y: 96; text: "of " + school.chapters + " chapters done"; size: 12 }
                SubjectBar { x: 22; y: 128; width: parent.width - 44; part: school.chapters ? school.complete / school.chapters : 0; tint: Reward.done.bar }
            }
            Tap {
                id: cont
                anchors.right: parent.right
                width: parent.width * 0.62 - 7; height: parent.height; ringRadius: 24
                visible: !!school.resume
                Accessible.name: school.resume ? "Continue " + school.resume.chapter.title : ""
                onClicked: school.open(school.resume.subject.id, school.resume.chapter.id)
                Rectangle { anchors.fill: parent; radius: 24; color: cont.hovered ? Theme.sel : Theme.s3 }
                Cover { x: parent.width - width - 8; y: 8; width: Math.round(parent.width * 0.36); height: parent.height - 16; corner: 18; group: "academic"
                    hue: school.hue(school.resume ? school.resume.subject : null); topic: school.resume ? school.resume.subject.title : "" }
                Column {   // the words, then the button under them, so that neither can cover the other
                    id: carry
                    x: 22; y: 16; width: parent.width * 0.64 - 40; spacing: 4
                    Label { text: school.resume && school.resume.started ? "Carry on" : "Start here"; size: 12; font.weight: Font.DemiBold; color: school.resume ? school.tintOf(school.resume.subject) : Theme.accent }
                    Label { width: parent.width; text: school.resume ? school.resume.chapter.title : ""; size: 19; font.weight: Font.DemiBold; elide: Text.ElideRight }
                    Label { width: parent.width; text: school.resume ? school.resume.chapter.title_bn : ""; size: 14; color: Theme.text2; elide: Text.ElideRight }
                    Muted { width: parent.width; size: 12; elide: Text.ElideRight; maximumLineCount: 1
                        text: school.resume ? school.shortName(school.resume.subject) + " · " + school.number(school.resume.chapter) + " · " + school.state(school.resume.chapter) : "" }
                    Item { width: 1; height: 4 }
                    GameButton {
                        meaning: "xp"; icon: "play"; implicitHeight: 46
                        label: school.resume && school.resume.started ? "Continue" : "Start"
                        onClicked: cont.clicked()
                    }
                }
            }
        }
        Repeater {
            model: ["Science", "Languages", "More subjects"]
            Column {
                id: row
                required property string modelData
                required property int index
                readonly property var list: school.subjects.filter(function (s) { return school.group(s) === row.index })
                visible: list.length > 0
                width: shelf.width - 14; spacing: 10
                Label { text: row.modelData; size: 16; font.weight: Font.DemiBold }
                Flow {
                    width: parent.width; spacing: 14
                    Repeater {
                        model: row.list
                        Tap {
                            id: card
                            required property var modelData
                            readonly property int per: Math.max(2, Math.floor((row.width + 14) / 244))
                            width: Math.floor((row.width - (per - 1) * 14) / per); height: 210; ringRadius: 20
                            Accessible.name: modelData.title + ", " + modelData.complete + " of " + modelData.chapters.length + " chapters done"
                            onClicked: school.open(modelData.id, "")
                            Rectangle { anchors.fill: parent; radius: 20; color: card.hovered ? Theme.sel : Theme.s3 }
                            Cover { x: 6; y: 6; width: parent.width - 12; height: 112; corner: 16; group: "academic"; hue: school.hue(card.modelData); topic: card.modelData.title }
                            Label { x: 14; y: 126; width: parent.width - 28; text: school.shortName(card.modelData); size: 14; font.weight: Font.DemiBold; elide: Text.ElideRight }
                            Label { x: 14; y: 146; width: parent.width - 28; text: card.modelData.title_bn === card.modelData.title ? "" : card.modelData.title_bn; size: 12; color: Theme.text2; elide: Text.ElideRight }
                            SubjectBar { x: 14; y: 174; width: parent.width - 28; part: card.modelData.chapters.length ? card.modelData.complete / card.modelData.chapters.length : 0; tint: school.tintOf(card.modelData) }
                            Muted { x: 14; y: 188; size: 11; text: card.modelData.complete + " of " + card.modelData.chapters.length + " chapters" }
                        }
                    }
                }
            }
        }
        Column {
            visible: school.others.length > 0
            width: shelf.width - 14; spacing: 10
            Label { text: "From your parent"; size: 16; font.weight: Font.DemiBold }
            Flow {
                width: parent.width; spacing: 14
                Repeater {
                    model: school.others
                    Tap {
                        id: mine
                        required property var modelData
                        required property int index
                        width: 230; height: 176; ringRadius: 20
                        Accessible.name: modelData.title
                        onClicked: school.host.course = modelData.id
                        Rectangle { anchors.fill: parent; radius: 20; color: mine.hovered ? Theme.sel : Theme.s3 }
                        Cover { x: 6; y: 6; width: parent.width - 12; height: 104; corner: 16; group: "academic"; hue: school.host.hueOf(mine.index); topic: mine.modelData.title }
                        Label { x: 14; y: 118; width: parent.width - 28; text: mine.modelData.title; size: 14; font.weight: Font.DemiBold; elide: Text.ElideRight }
                        SubjectBar { x: 14; y: 146; width: parent.width - 28; part: mine.modelData.total ? mine.modelData.done / mine.modelData.total : 0 }
                        Muted { x: 14; y: 158; size: 11; text: mine.modelData.done + " of " + mine.modelData.total + " done" }
                    }
                }
            }
        }
        Item { width: 1; height: 8 }
    }

    // ---------- one subject: its chapters on a winding path ----------
    Item {
        anchors.fill: parent
        visible: school.depth === 1

        ListView {
            id: path
            anchors.fill: parent; anchors.margins: 8
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            cacheBuffer: 500
            readonly property var bends: [-0.7, 0, 0.7, 1, 0.7, 0, -0.7, -1]
            readonly property real sway: Math.max(60, Math.min(300, width * 0.24))
            readonly property var rows: {
                var out = [], s = school.subject, k = 0
                if (!s) return out
                s.chapters.forEach(function (c, i) {
                    if (c.part && (i === 0 || s.chapters[i - 1].part !== c.part)) { out.push({kind: "part", title: school.partName(s, c), sub: school.partBangla(s, c), h: 66, off: 0}); k = 0 }
                    out.push({kind: "chapter", c: c, h: 108, off: path.bends[k % 8], k: k})
                    k++
                })
                return out
            }
            readonly property string nextId: { var c = school.nextIn(school.subject, school.host.info.opened || ""); return c ? c.id : "" }
            function home() {
                for (var i = 0; i < rows.length; i++) if (rows[i].kind === "chapter" && rows[i].c.id === nextId) { if (i > 2) positionViewAtIndex(i, ListView.Center); else positionViewAtBeginning(); return }
                positionViewAtBeginning()
            }
            function jump(part) { for (var i = 0; i < rows.length; i++) if (rows[i].kind === "part" && rows[i].title === part) return positionViewAtIndex(i, ListView.Beginning) }
            model: rows.length
            footer: Item { width: path.width; height: 24 }

            header: Item {
                width: path.width; height: school.subject && school.subject.parts.length ? 196 : 148
                Cover { x: 16; y: 10; width: 210; height: 124; corner: 20; group: "academic"; hue: school.hue(school.subject); topic: school.subject ? school.subject.title : "" }
                Column {
                    x: 246; y: 18; width: parent.width - x - 200; spacing: 4
                    Label { width: parent.width; text: school.subject ? school.shortName(school.subject) : ""; size: 26; font.weight: Font.DemiBold; elide: Text.ElideRight }
                    Label { width: parent.width; text: school.subject && school.subject.title_bn !== school.subject.title ? school.subject.title_bn : ""; size: 14; color: Theme.text2; elide: Text.ElideRight }
                    Muted { size: 12; text: school.subject ? (school.subject.complete || 0) + " of " + school.subject.chapters.length + " chapters done" : "" }
                    SubjectBar { width: Math.min(360, parent.width); part: school.subject && school.subject.chapters.length ? school.subject.complete / school.subject.chapters.length : 0; tint: school.tintOf(school.subject) }
                }
                GameButton {
                    visible: path.nextId !== ""
                    anchors.right: parent.right; anchors.rightMargin: 20; y: 46; meaning: "xp"; icon: "play"; label: "Continue"
                    onClicked: school.openChapter(path.nextId)
                }
                Row {
                    x: 16; y: 148; spacing: 8
                    Repeater {
                        model: school.subject ? school.subject.parts : []
                        Cta { required property var modelData; ghost: true; small: true; label: modelData.title; onClicked: path.jump(modelData.title) }
                    }
                }
            }

            delegate: Item {
                id: cell
                required property int index
                readonly property var r: path.rows[index] || ({kind: "", h: 0, off: 0})
                readonly property var after: path.rows[index + 1] || null
                readonly property var c: r.kind === "chapter" ? r.c : null
                readonly property real cx: path.width / 2 + r.off * path.sway
                readonly property bool now: !!c && c.id === path.nextId
                readonly property bool done: !!c && c.complete
                readonly property color face: done ? Reward.done.fill : now ? school.tintOf(school.subject) : c && c.closed ? Theme.s3 : Theme.sel
                width: path.width; height: r.h
                z: index

                Image {   // the road on to the next chapter
                    readonly property int dx: cell.after ? Math.round((cell.after.off - cell.r.off) * path.sway) : 0
                    visible: !!cell.c && !!cell.after && cell.after.kind === "chapter"
                    x: Math.min(cell.cx, cell.cx + dx) - 20; y: cell.r.h / 2 - 12
                    width: Math.abs(dx) + 40; height: cell.r.h + 24
                    sourceSize: Qt.size(width, height)
                    source: !visible ? "" : Theme.img("road", "" + dx, Theme.hex(cell.done ? Reward.done.fill : Theme.s3)) + "/" + Theme.hex(Qt.darker(cell.done ? Reward.done.fill : Theme.s3, 1.35)) + (cell.done ? "/walked" : "")
                }

                Item {   // a part of the book begins
                    visible: cell.r.kind === "part"
                    anchors.fill: parent
                    Rectangle { x: 24; y: 33; width: parent.width / 2 - 170; height: 1; color: Theme.line2 }
                    Rectangle { anchors.right: parent.right; anchors.rightMargin: 24; y: 33; width: parent.width / 2 - 170; height: 1; color: Theme.line2 }
                    Label { y: 14; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: cell.r.title || ""; size: 17; font.weight: Font.DemiBold }
                    Label { y: 39; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: cell.r.sub || ""; size: 13; color: Theme.text2 }
                }

                Item {
                    visible: !!cell.c
                    anchors.fill: parent
                    Rectangle {   // where to carry on
                        visible: cell.now
                        x: cell.cx - 50; y: parent.height / 2 - 50; width: 100; height: 100; radius: 50
                        color: Theme.tint(school.tintOf(school.subject), 0.2); border.width: 2; border.color: school.tintOf(school.subject)
                    }
                    Tap {
                        id: node
                        x: cell.cx - 36; y: parent.height / 2 - 38; width: 72; height: 76; ringRadius: 36
                        Accessible.name: cell.c ? school.number(cell.c) + ", " + cell.c.title + ", " + school.state(cell.c) : ""
                        onClicked: school.openChapter(cell.c.id)
                        Image {
                            anchors.fill: parent; sourceSize: Qt.size(width, height)
                            source: !cell.c ? "" : Theme.img("step", "audio", Theme.hex(cell.face)) + "/" + Theme.hex(Qt.darker(cell.face, 1.45)) + (cell.c.gold ? "/gold" : "")
                        }
                        Label {
                            visible: !!cell.c && !cell.done && !cell.c.closed && cell.c.studied !== "waiting"
                            width: parent.width; y: 21; horizontalAlignment: Text.AlignHCenter
                            text: cell.c ? cell.c.number : ""; size: 22; font.weight: Font.Bold
                            color: cell.now ? Theme.ok(0.2, 0.05, school.hue(school.subject)) : Theme.text
                        }
                        Gl {
                            visible: !!cell.c && (cell.done || cell.c.closed || cell.c.studied === "waiting")
                            anchors.horizontalCenter: parent.horizontalCenter; y: 20; size: 28
                            name: cell.done ? "check" : cell.c && cell.c.closed ? "lock" : "clock"; color: cell.c && cell.c.gold ? "#3d2800" : cell.done ? Reward.done.onFill : Theme.text3
                        }
                    }
                    Column {
                        readonly property bool rightSide: cell.r.off < 0.01
                        x: rightSide ? cell.cx + 62 : cell.cx - 62 - width
                        width: Math.min(380, path.width / 2 - 84); anchors.verticalCenter: parent.verticalCenter; spacing: 2
                        Label { width: parent.width; horizontalAlignment: parent.rightSide ? Text.AlignLeft : Text.AlignRight; text: cell.c ? cell.c.title : ""; size: cell.now ? 16 : 14; font.weight: cell.now ? Font.DemiBold : Font.Medium; elide: Text.ElideRight; color: cell.c && cell.c.closed ? Theme.text3 : Theme.text }
                        Label { width: parent.width; horizontalAlignment: parent.rightSide ? Text.AlignLeft : Text.AlignRight; text: cell.c && cell.c.title_bn !== cell.c.title ? cell.c.title_bn : ""; visible: text !== ""; size: 13; color: Theme.text2; elide: Text.ElideRight }
                        Muted { width: parent.width; horizontalAlignment: parent.rightSide ? Text.AlignLeft : Text.AlignRight; size: 11; elide: Text.ElideRight; maximumLineCount: 1
                            text: cell.c ? school.number(cell.c) + " · " + school.state(cell.c) : ""; color: cell.done ? Reward.done.bar : Theme.text2 }
                    }
                }
            }
        }
        Connections { target: school; function onSubjectIdChanged() { Qt.callLater(path.home) } }
    }

    // ---------- one chapter: its tutorials ----------
    Scroll {
        id: page
        anchors.fill: parent; anchors.margins: 16; anchors.bottomMargin: 0
        visible: school.depth === 2
        spacing: 12
        readonly property var c: school.chapter
        readonly property var rows: {
            var out = [], c = school.chapter, s = school.subject
            if (!c) return out
            function add(t) { school.host.thingsOf(t, s, c, c.closed).forEach(function (x) { out.push({thing: x, topic: t}) }) }
            c.topics.filter(function (t) { return !t.head || !c.heads.some(function (h) { return h.id === t.head }) }).forEach(add)
            c.heads.forEach(function (h) {
                var own = c.topics.filter(function (t) { return t.head === h.id })
                if (!own.length) return
                out.push({head: h.title})
                own.forEach(add)
            })
            return out
        }
        function kind(t, x) { return t.tut || (x.type === "note" ? "text" : x.type === "check" ? "todo" : x.type === "practice" ? "quiz" : "video") }
        function rule(t, x) {
            var k = kind(t, x)
            if (k === "audio") return "Listen to the end"
            if (k === "video" || k === "youtube") return "Watch to the end"
            if (k === "text") return "Read to the end"
            if (k === "todo") return x.check && t.checks && t.checks.length && t.checks[0].approve === false ? "Tick every step" : "Tick every step, then your parent checks"
            return "Score " + (t.pass || 60) + "% to pass"
        }
        function word(k) { return {video: "Video", youtube: "Video", audio: "Audio", text: "Reading", todo: "To-do", quiz: "Quiz"}[k] }

        Rectangle {
            width: page.width - 14; height: head.height + 40; radius: 24; color: Theme.s3
            Cover { anchors.right: parent.right; anchors.rightMargin: 8; y: 8; width: Math.round(parent.width * 0.3); height: parent.height - 16; corner: 18; group: "academic"; hue: school.hue(school.subject); topic: school.subject ? school.subject.title : "" }
            Column {
                id: head
                x: 22; y: 20; width: parent.width * 0.7 - 44; spacing: 5
                Label { width: parent.width; size: 12; font.weight: Font.DemiBold; color: school.tintOf(school.subject); elide: Text.ElideRight
                    text: page.c ? school.shortName(school.subject) + (page.c.part ? " · " + school.partName(school.subject, page.c) : "") + " · " + school.number(page.c) : "" }
                Label { width: parent.width; text: page.c ? page.c.title : ""; size: 24; font.weight: Font.DemiBold; wrapMode: Text.WordWrap }
                Label { width: parent.width; text: page.c && page.c.title_bn !== page.c.title ? page.c.title_bn : ""; visible: text !== ""; size: 16; color: Theme.text2; wrapMode: Text.WordWrap }
                Label { width: parent.width; text: page.c ? page.c.author_bn || "" : ""; visible: text !== ""; size: 13; color: Theme.text3 }
                Row {
                    spacing: 8
                    Rectangle { width: 10; height: 10; radius: 5; anchors.verticalCenter: parent.verticalCenter; color: page.c && page.c.complete ? Reward.done.bar : Theme.line2 }
                    Muted { size: 12; text: page.c ? school.state(page.c) : "" }
                }
            }
        }

        // nothing attached yet: the book is the lesson
        Rectangle {
            visible: !!page.c && page.c.total === 0 && page.c.topics.length === 0
            width: page.width - 14; height: 132; radius: 24; color: Theme.s3
            Art { x: 22; anchors.verticalCenter: parent.verticalCenter; size: 64; source: Theme.img("app", "academic") }
            Column {
                x: 106; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 400; spacing: 5
                Label { width: parent.width; text: !page.c ? "" : page.c.gold ? "Gold. You have revised it twice." : page.c.complete ? "You studied this from your book" : page.c.studied === "waiting" ? "Waiting for your parent to check" : "Study this one from your book"; size: 16; font.weight: Font.DemiBold; wrapMode: Text.WordWrap }
                Muted { width: parent.width; size: 12; wrapMode: Text.WordWrap
                    text: !page.c || page.c.gold || page.c.studied === "waiting" ? "" : page.c.complete ? (page.c.revise_waiting ? "Your parent is checking your revision." : (page.c.revised > 0 ? "1 of 2 revisions. " : "Revise it on two days to turn it gold. ") + (page.c.may_revise ? "" : "Come back tomorrow."))
                        : page.c.studied === "back" ? "Your parent asked you to study it once more." : "When you have finished the chapter, mark it here." }
            }
            GameButton {
                visible: !!page.c && !page.c.complete && page.c.studied !== "waiting" && !page.c.closed
                anchors.right: parent.right; anchors.rightMargin: 22; anchors.verticalCenter: parent.verticalCenter
                meaning: "done"; icon: "check"; label: "I studied this chapter"
                onClicked: Theme.act("chapter_studied", {chapter: page.c.id})
            }
            GameButton {
                visible: !!page.c && !!page.c.may_revise && !page.c.closed
                anchors.right: parent.right; anchors.rightMargin: 22; anchors.verticalCenter: parent.verticalCenter
                meaning: "done"; icon: "check"; label: "Revise"
                onClicked: Theme.act("chapter_revise", {id: page.c.id})
            }
        }

        Repeater {
            model: page.rows
            Item {
                id: line
                required property var modelData
                required property int index
                readonly property var t: modelData.topic || null
                readonly property var row: modelData.thing || null
                readonly property string kind: row ? page.kind(t, row) : ""
                readonly property color face: row && row.done ? Reward.done.fill : row && row.locked ? Theme.s3 : school.tintOf(school.subject)
                width: page.width - 14; height: row ? 92 : 40

                Label { visible: !line.row; x: 8; anchors.bottom: parent.bottom; anchors.bottomMargin: 4; text: line.modelData.head || ""; size: 15; font.weight: Font.DemiBold }

                Tap {
                    id: tut
                    visible: !!line.row
                    anchors.fill: parent; ringRadius: 22
                    enabled: !!line.row && !line.row.locked
                    Accessible.name: line.row ? page.word(line.kind) + ", " + line.row.title + ", " + page.rule(line.t, line.row) : ""
                    onClicked: school.host.begin(line.row)
                    Rectangle { anchors.fill: parent; radius: 22; color: tut.hovered && tut.enabled ? Theme.sel : Theme.s3 }
                    Image {
                        x: 18; anchors.verticalCenter: parent.verticalCenter; width: 62; height: 67; sourceSize: Qt.size(width, height)
                        // each kind has its own shape
                        source: !line.row ? "" : Theme.img("step", line.kind === "audio" ? "audio" : line.kind === "text" ? "note" : line.kind === "todo" ? "check" : line.kind === "quiz" ? "practice" : "video", Theme.hex(line.face)) + "/" + Theme.hex(Qt.darker(line.face, 1.45)) + (line.row.done && line.row.revised >= 2 ? "/gold" : "")
                        Gl { x: (parent.width - width) / 2; y: parent.height * 0.44 - height / 2; size: 24
                            name: !line.row ? "play" : line.row.done ? "check" : line.row.locked ? "lock" : line.kind === "audio" ? "audio" : line.kind === "text" ? "doc" : line.kind === "todo" ? "checklist" : line.kind === "quiz" ? "target" : "play"
                            color: line.row && line.row.done ? (line.row.revised >= 2 ? "#3d2800" : Reward.done.onFill) : line.row && line.row.locked ? Theme.text3 : Theme.ok(0.2, 0.05, school.hue(school.subject)) }
                    }
                    Column {
                        x: 98; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 320; spacing: 3
                        Label { width: parent.width; text: line.row ? line.row.title : ""; size: 16; font.weight: Font.DemiBold; elide: Text.ElideRight }
                        Muted { width: parent.width; size: 12; elide: Text.ElideRight; maximumLineCount: 1; text: line.row ? page.word(line.kind) + " · " + page.rule(line.t, line.row) : "" }
                    }
                    Label {
                        anchors.right: parent.right; anchors.rightMargin: 22; anchors.verticalCenter: parent.verticalCenter
                        width: 190; horizontalAlignment: Text.AlignRight; elide: Text.ElideRight
                        text: line.row ? (!line.row.done ? line.row.word : line.row.revised >= 2 ? "Gold" : line.row.revised > 0 ? "1 of 2 revisions" : "Done") : ""; size: 13; font.weight: Font.DemiBold
                        color: line.row && line.row.done ? (line.row.revised >= 2 ? Theme.goldInk : Reward.done.bar) : line.row && line.row.state === "back" ? Theme.lesson : Reward.xp.bar
                    }
                }
            }
        }
        Item { width: 1; height: 8 }
    }
}
