// One curriculum as a road: each unit starts with its badge, its steps wind downwards, every kind of step has its
// own shape, and the unit ends at a trophy. Only the rows on screen exist, so a long curriculum stays smooth.
import QtQuick
import FeatherUI 1.0

ListView {
    id: path
    property var host                  // the learning app
    property var course: host.shown
    readonly property var bends: [0, 0.7, 1, 0.7, 0, -0.7, -1, -0.7]
    readonly property real sway: Math.max(60, Math.min(150, width / 2 - 330))

    // everything on the road, top to bottom
    readonly property var rows: {
        var out = [], mine = course ? host.exams.filter(function (e) { return e.track === path.course.id }) : []
        if (!course) return out
        course.chapters.forEach(function (c, at) {
            out.push({kind: "head", at: at, chapter: c, label: c.module !== "" && (at === 0 || course.chapters[at - 1].module !== c.module) ? c.module : "", h: 112, off: 0})
            var k = 0
            c.things.forEach(function (x) { out.push({kind: "step", thing: x, k: k, h: 96, off: path.bends[k % 8]}); k++ })
            mine.filter(function (e) { return e.chapter === c.title || (e.chapter === "" && at === course.chapters.length - 1) })
                .forEach(function (e) { out.push({kind: "exam", exam: e, k: k, h: 96, off: path.bends[k % 8]}); k++ })
            if (k > 0) out.push({kind: "end", chapter: c, h: 128, off: 0})
        })
        return out
    }
    readonly property int here: {
        for (var i = 0; i < rows.length; i++) if (rows[i].kind === "step" && isNext(rows[i].thing)) return i
        return -1
    }
    function isNext(x) { var n = course ? course.next : null; return !!n && n.topic === x.topic && n.type === x.type && n.check === x.check }
    function shape(type) { return type === "video" ? "video" : type === "note" ? "note" : type === "check" ? "check" : "practice" }
    function walked(r) { return r.kind === "step" ? r.thing.done : r.kind === "exam" ? r.exam.best >= 0 : false }
    // -1 until it is finished, then the times it was revised; 2 is gold
    function level(r) { return r && r.kind === "step" && r.thing.done ? r.thing.revised : -1 }
    // the unit the child is in, and a way to jump to any of them
    readonly property int unit: { for (var i = here; i >= 0; i--) if (rows[i] && rows[i].kind === "head") return rows[i].at; return 0 }
    function jump(at) { for (var i = 0; i < rows.length; i++) if (rows[i].kind === "head" && rows[i].at === at) return positionViewAtIndex(i, ListView.Beginning) }
    function home() { if (here > 2) positionViewAtIndex(here, ListView.Center); else positionViewAtBeginning() }

    model: rows.length
    cacheBuffer: 400
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    onCourseChanged: Qt.callLater(home)
    onVisibleChanged: if (visible) Qt.callLater(home)
    footer: Item { width: path.width; height: 24 }

    header: Item {
        width: path.width; height: 132
        readonly property real part: path.course && path.course.total ? path.course.done / path.course.total : 0
        Badge { id: big; x: 24; y: 8; size: 112; hue: path.course ? path.host.hueOf(path.host.courses.indexOf(path.course)) : 0; topic: path.course ? path.course.title : ""; group: path.host.kind; tint: path.host.tint; value: parent.part; shut: !!path.course && path.course.closed }
        Column {
            x: 156; anchors.verticalCenter: big.verticalCenter; spacing: 5; width: parent.width - x - 240
            Label { width: parent.width; text: path.course ? path.course.title : ""; size: 26; tight: -0.02; font.weight: Font.DemiBold; elide: Text.ElideRight }
            Muted { size: 13; text: !path.course ? "" : path.course.done + " of " + path.course.total + " steps done" }
        }
        GameButton { visible: !!path.course && !!path.course.next; anchors.right: parent.right; anchors.rightMargin: 24; anchors.verticalCenter: big.verticalCenter; meaning: "xp"; implicitHeight: 48; icon: "play"; label: "Continue"; onClicked: path.host.begin(path.course.next) }
    }

    delegate: Item {
        id: cell
        readonly property var r: path.rows[index] || ({kind: "", h: 0, off: 0})
        readonly property var after: path.rows[index + 1] || null
        readonly property real cx: path.width / 2 + r.off * path.sway
        readonly property bool current: r.kind === "step" && path.here === index
        readonly property bool shut: r.kind === "step" ? r.thing.locked : r.kind === "exam" ? !(r.exam.running || r.exam.left > 0) : false
        readonly property bool done: path.walked(r)
        readonly property int gold: path.level(r)
        readonly property bool goldOn: gold >= 2 && path.level(after) >= 2
        readonly property bool rightSide: r.off > 0.01 || (r.off > -0.01 && (r.k || 0) % 8 === 0)
        width: path.width; height: r.h
        z: index               // a later row is drawn over the road coming down into it

        // the road to the next step
        Image {
            readonly property int dx: cell.after ? Math.round((cell.after.off - cell.r.off) * path.sway) : 0
            visible: (cell.r.kind === "step" || cell.r.kind === "exam") && cell.after !== null && cell.after.kind !== "head"
            x: Math.min(cell.cx, cell.cx + dx) - 20; y: cell.r.h / 2 - 12
            width: Math.abs(dx) + 40; height: cell.after ? (cell.r.h + cell.after.h) / 2 + 24 : 0
            sourceSize: Qt.size(width, height)
            source: !visible ? "" : cell.goldOn ? Theme.img("road", "" + dx, "d9a92c") + "/80590a/gold"
                : Theme.img("road", "" + dx, Theme.hex(cell.done ? path.host.tint : Theme.s3)) + "/" + Theme.hex(Qt.darker(cell.done ? path.host.tint : Theme.s3, 1.35)) + (cell.done ? "/walked" : "")
        }

        // ---------- the start of a unit ----------
        Item {
            visible: cell.r.kind === "head"
            anchors.fill: parent
            readonly property var c: cell.r.chapter || null
            Rectangle { x: 24; y: 4; width: parent.width - 48; height: 1; color: Theme.line; visible: (cell.r.at || 0) > 0 }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter; y: 16; spacing: 16
                Badge { size: 80; hue: path.course ? path.host.hueOf(path.host.courses.indexOf(path.course)) : 0; number: (cell.r.at || 0) + 1; tint: path.host.tint; shut: !!parent.parent.c && parent.parent.c.closed
                    value: parent.parent.c && parent.parent.c.total ? parent.parent.c.done / parent.parent.c.total : 0 }
                Column {
                    anchors.verticalCenter: parent.verticalCenter; spacing: 3
                    Label { visible: !!cell.r.label; text: cell.r.label || ""; size: 11; font.weight: Font.DemiBold; color: path.host.tint }
                    Label { text: parent.parent.parent.c ? parent.parent.parent.c.title : ""; size: 18; font.weight: Font.DemiBold; width: Math.min(360, implicitWidth); elide: Text.ElideRight }
                    Muted { size: 12; text: !parent.parent.parent.c ? "" : parent.parent.parent.c.closed ? "Locked by your parent" : parent.parent.parent.c.done + " of " + parent.parent.parent.c.total + " done" }
                }
            }
        }

        // ---------- a step or an exam ----------
        Item {
            visible: cell.r.kind === "step" || cell.r.kind === "exam"
            anchors.fill: parent
            readonly property string title: cell.r.kind === "exam" ? cell.r.exam.title : cell.r.thing ? cell.r.thing.title : ""
            readonly property string sub: cell.r.kind === "exam" ? "Exam · " + (cell.r.exam.best >= 0 ? "best " + cell.r.exam.best + " of " + cell.r.exam.total : cell.r.exam.total + " questions")
                : cell.r.thing ? path.host.under(cell.r.thing) : ""
            Rectangle {   // where you are
                visible: cell.current
                x: cell.cx - 56; y: parent.height / 2 - 56; width: 112; height: 112; radius: 56
                color: Theme.tint(path.host.tint, 0.22)
                border.width: 2; border.color: path.host.tint
            }
            Tap {
                id: node
                readonly property int big: cell.current ? 84 : 66
                readonly property color face: cell.done || cell.current ? path.host.tint : cell.shut ? Theme.s3 : Theme.sel
                x: cell.cx - width / 2; y: (cell.height - height) / 2
                width: big; height: Math.round(big * 1.08); ringRadius: 24
                enabled: !cell.shut && cell.r.kind !== "head"
                Accessible.name: parent.title + ", " + parent.sub
                onClicked: cell.r.kind === "exam" ? path.host.startExam(cell.r.exam.id) : path.host.begin(cell.r.thing)
                Image {
                    anchors.fill: parent; sourceSize: Qt.size(width, height)
                    source: cell.r.kind !== "step" && cell.r.kind !== "exam" ? "" : Theme.img("step", cell.r.kind === "exam" ? "exam" : path.shape(cell.r.thing.type), Theme.hex(node.face)) + "/" + Theme.hex(Qt.darker(node.face, 1.45)) + (cell.gold >= 2 ? "/gold" : "")
                }
                Gl {
                    x: (parent.width - width) / 2; y: parent.height * 0.44 - height / 2
                    size: node.big * 0.38
                    name: cell.done ? "check" : cell.shut ? "lock" : cell.r.kind === "exam" ? "cap" : cell.r.thing && cell.r.thing.state === "waiting" ? "clock" : cell.r.thing && cell.r.thing.type === "video" ? "play" : path.host.icon(cell.r.thing ? cell.r.thing.type : "")
                    color: cell.gold >= 2 ? "#3d2800" : cell.done || cell.current ? path.host.tintInk : cell.shut ? Theme.text3 : Theme.text
                }
                // how many times it has been gone over: three marks
                GoldMarks { visible: cell.gold >= 1; level: Math.max(0, cell.gold); anchors.horizontalCenter: parent.horizontalCenter; anchors.bottom: parent.bottom; anchors.bottomMargin: -5 }
                Repeater {   // a short shine as a fully gold step comes into view
                    model: cell.gold >= 2 ? [[0.02, 0.1, 15, 0], [0.82, 0.02, 20, 180], [0.9, 0.6, 12, 360]] : []
                    Gl {
                        id: spark
                        x: node.width * modelData[0]; y: node.height * modelData[1]; size: modelData[2]; name: "sparkle-fill"; color: "#fbe38a"
                        scale: 0.55
                        SequentialAnimation on scale {
                            PauseAnimation { duration: 250 + modelData[3] }
                            NumberAnimation { to: 1.35; duration: 220; easing.type: Easing.OutCubic }
                            NumberAnimation { to: 0.75; duration: 320; easing.type: Easing.InOutCubic }
                        }
                    }
                }
            }
            Column {
                x: cell.rightSide ? cell.cx + 66 : cell.cx - 66 - width
                width: 240; anchors.verticalCenter: parent.verticalCenter; spacing: 3
                Label { width: parent.width; horizontalAlignment: cell.rightSide ? Text.AlignLeft : Text.AlignRight; text: parent.parent.title; size: cell.current ? 16 : 14; font.weight: cell.current ? Font.DemiBold : Font.Medium; elide: Text.ElideRight; color: cell.shut ? Theme.text3 : Theme.text }
                Muted { width: parent.width; horizontalAlignment: cell.rightSide ? Text.AlignLeft : Text.AlignRight; text: parent.parent.sub; size: 12; elide: Text.ElideRight; maximumLineCount: 1; color: cell.r.thing && cell.r.thing.state === "back" ? Theme.lesson : cell.gold >= 2 ? Theme.goldInk : cell.done ? path.host.tint : Theme.text2 }
                Label { visible: cell.current; width: parent.width; horizontalAlignment: cell.rightSide ? Text.AlignLeft : Text.AlignRight; text: "You are here"; size: 11; font.weight: Font.DemiBold; color: path.host.tint }
            }
        }

        // ---------- the end of a unit ----------
        Item {
            visible: cell.r.kind === "end"
            anchors.fill: parent
            readonly property var c: cell.r.kind === "end" ? cell.r.chapter : null
            readonly property bool won: !!c && c.total > 0 && c.done >= c.total
            readonly property bool gilt: won && c.things.every(function (x) { return x.done && x.revised >= 2 })
            Image {
                anchors.horizontalCenter: parent.horizontalCenter; y: 16; width: 70; height: 76; sourceSize: Qt.size(width, height)
                source: cell.r.kind !== "end" ? "" : Theme.img("step", "trophy", Theme.hex(parent.gilt ? "#e8bc45" : parent.won ? Reward.done.fill : Theme.s3)) + "/" + Theme.hex(parent.gilt ? "#80590a" : Qt.darker(parent.won ? Reward.done.fill : Theme.s3, 1.45)) + (parent.gilt ? "/gold" : "")
                Gl { x: (parent.width - width) / 2; y: parent.height * 0.44 - height / 2; size: 28; name: "trophy"; color: parent.parent.gilt ? "#3d2800" : parent.parent.won ? Reward.done.onFill : Theme.text3 }
            }
            Muted { anchors.horizontalCenter: parent.horizontalCenter; y: 98; size: 12; text: !parent.c ? "" : parent.won ? "Chapter complete" : (parent.c.total - parent.c.done) + " more to finish this chapter" }
        }
    }

    // the road ends softly at the panel's rounded edge
}
