// The next lesson and the constellation of its path: one star for each lesson, lit when done.
import QtQuick
import "."

Card {
    id: j
    glass: true
    property var next: null
    property string track
    property var paths: []
    property bool chooser: false
    signal picked(string name)
    readonly property var all: (S.lessons || []).filter(function (x) { return x.track === j.track })
    readonly property int cur: { for (var i = 0; i < all.length; i++) if (next && all[i].id === next.id) return i; return all.length - 1 }
    readonly property int first: Math.max(0, Math.min(all.length - 8, cur - 6))
    readonly property string rowsText: JSON.stringify(all.slice(first, first + 8).map(function (l) { return {id: l.id, title: l.title, done: !!l.done, locked: !!l.locked} }))
    readonly property var rows: JSON.parse(rowsText)
    readonly property var at: [[46, 262], [112, 292], [182, 258], [196, 184], [262, 142], [338, 170], [398, 232], [486, 212]]
    readonly property var few: [[], [3], [2, 5], [1, 3, 5], [1, 3, 5, 6]]
    function seat(i) { return rows.length < 5 ? few[rows.length][i] || 0 : Math.round(i * (at.length - 1) / (rows.length - 1)) }
    readonly property int done: all.filter(function (x) { return x.done }).length
    readonly property real infoW: Math.min(272, Math.round(width * 0.34))

    Item {
        id: info
        x: 24; y: 22
        width: j.infoW - 24
        height: parent.height - 42
        Column {
            width: parent.width
            spacing: 4
            Label { width: parent.width; text: !j.next ? "All done" : j.next.chapter ? j.next.chapter : j.track; size: 24; tight: -0.025; font.weight: Font.DemiBold; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight }
            Muted { width: parent.width; text: j.done + " of " + j.all.length + " stars lit." + (j.next && j.next.subject ? " " + Theme.kinds[j.next.kind][1] + ", " + j.next.subject + "." : "") }
            // one chip per path, so the child can go subject by subject
            Flow {
                id: chips
                visible: j.chooser && j.paths.length > 1
                // shown only where they fit above the next lesson
                readonly property bool fits: y + height <= info.height - below.height - 6
                opacity: fits ? 1 : 0
                enabled: fits
                width: parent.width
                topPadding: 8
                spacing: 4
                Repeater {
                    model: j.paths.slice(0, 6)
                    Tap {
                        width: Math.min(word.implicitWidth + 20, parent.width); height: 26; ringRadius: 13
                        onClicked: j.picked(modelData.track)
                        Rectangle { anchors.fill: parent; radius: 13; color: j.track === modelData.track ? Theme.tint(Theme.accent, 0.18) : parent.hovered ? Theme.s2 : Theme.s1 }
                        Label { id: word; anchors.centerIn: parent; width: Math.min(implicitWidth, parent.width - 14); elide: Text.ElideRight; text: modelData.name; size: 11.5; font.weight: Font.DemiBold; color: j.track === modelData.track ? Theme.accent : Theme.text2 }
                    }
                }
            }
        }
        Column {
            id: below
            anchors.bottom: parent.bottom
            width: parent.width
            Label { width: parent.width; elide: Text.ElideRight; text: !j.next ? "" : "Up next · +" + j.next.xp + " XP"; size: 13; font.weight: Font.DemiBold; color: Theme.accent }
            Label { width: parent.width; text: j.next ? j.next.title : "Well done"; size: 30; tight: -0.03; font.weight: Font.DemiBold; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight; lineHeight: 0.92 }
            Item { width: 1; height: 6 }
            Muted { width: parent.width; size: 13.5; elide: Text.ElideRight; wrapMode: Text.NoWrap; text: !j.next ? "Every lesson is finished." : j.next.video && !j.next.class_done ? "Starts with a video class" : j.next.mins ? j.next.mins + " min" : "Ready when you are" }
            Item { width: 1; height: 14 }
            Cta {
                height: 48
                label: !j.next ? "All lessons" : j.next.video && !j.next.class_done ? "▶  Watch class" : "▶  Start"
                onClicked: j.next ? sh.open("learn", j.next.id) : sh.open("learn")
            }
        }
    }

    Item {
        id: sky
        x: j.infoW + 14; y: 10
        width: parent.width - x - 10
        height: parent.height - 20
        readonly property real s: Math.min(width / 540, height / 350)
        readonly property real ox: (width - 540 * s) / 2
        readonly property real oy: (height - 350 * s) / 2
        function px(i) { return ox + j.at[j.seat(i)][0] * s }
        function py(i) { return oy + j.at[j.seat(i)][1] * s }
        Canvas {
            id: paint
            anchors.fill: parent
            readonly property string key: j.rowsText + width + "x" + height + Theme.accent
            onKeyChanged: requestPaint()
            function star(c, x, y, r) {
                var k = r * 0.18
                c.beginPath(); c.moveTo(x, y - r)
                c.quadraticCurveTo(x + k, y - k, x + r, y); c.quadraticCurveTo(x + k, y + k, x, y + r)
                c.quadraticCurveTo(x - k, y + k, x - r, y); c.quadraticCurveTo(x - k, y - k, x, y - r)
                c.fill()
            }
            function dot(c, x, y, r) { c.beginPath(); c.arc(x, y, r, 0, 2 * Math.PI); c.fill() }
            onPaint: {
                var c = getContext("2d"), w = width, h = height, s = sky.s, rows = j.rows, i, x, y
                c.reset()
                c.save()
                c.beginPath(); c.roundedRect(0, 0, w, h, 20, 20); c.clip()
                c.fillStyle = "#070a17"; c.fillRect(0, 0, w, h)
                var g = c.createRadialGradient(w * 0.7, h * 0.2, 0, w * 0.7, h * 0.2, Math.max(w, h) * 0.75)
                var a = Theme.accent
                g.addColorStop(0, Qt.rgba(a.r * 0.24 + 0.03, a.g * 0.24 + 0.055, a.b * 0.24 + 0.14, 1))
                g.addColorStop(1, "rgba(7,10,23,0)")
                c.fillStyle = g; c.fillRect(0, 0, w, h)
                for (i = 0; i < 90; i++) {
                    c.fillStyle = "rgba(255,255,255," + (0.2 + (i % 5) * 0.12) + ")"
                    dot(c, sky.ox + ((i * 137) % 640 - 50) * s, sky.oy + ((i * 89) % 420 - 35) * s, 0.5 + (i % 4) * 0.3)
                }
                c.lineCap = "round"
                for (i = 0; i + 1 < rows.length; i++) {
                    var lit = rows[i].done && rows[i + 1].done
                    var x1 = sky.px(i), y1 = sky.py(i), x2 = sky.px(i + 1), y2 = sky.py(i + 1)
                    if (lit) {
                        c.strokeStyle = Qt.rgba(a.r, a.g, a.b, 0.85); c.lineWidth = 2.2
                        c.beginPath(); c.moveTo(x1, y1); c.lineTo(x2, y2); c.stroke()
                    } else {   // dashes, drawn by hand: this canvas has no dash setting
                        var len = Math.hypot(x2 - x1, y2 - y1)
                        c.strokeStyle = "rgba(255,255,255,0.28)"; c.lineWidth = 1.5
                        for (var d = 0; d < len; d += 10) {
                            var t0 = d / len, t1 = Math.min(1, (d + 3) / len)
                            c.beginPath(); c.moveTo(x1 + (x2 - x1) * t0, y1 + (y2 - y1) * t0); c.lineTo(x1 + (x2 - x1) * t1, y1 + (y2 - y1) * t1); c.stroke()
                        }
                    }
                }
                for (i = 0; i < rows.length; i++) {
                    x = sky.px(i); y = sky.py(i)
                    var now = j.next && rows[i].id === j.next.id
                    if (rows[i].done) {
                        c.fillStyle = Qt.rgba(a.r, a.g, a.b, 0.18); dot(c, x, y, 17 * s)
                        c.fillStyle = "#ffffff"; star(c, x, y, 17 * s)
                    } else if (now) {
                        c.strokeStyle = Qt.rgba(a.r, a.g, a.b, 0.45); c.lineWidth = 2; c.beginPath(); c.arc(x, y, 30 * s, 0, 2 * Math.PI); c.stroke()
                        c.fillStyle = Theme.accent; dot(c, x, y, 19 * s)
                        c.fillStyle = "#06110c"; star(c, x, y, 12 * s)
                        c.strokeStyle = "rgba(255,255,255,0.9)"; c.lineWidth = 1.5; c.beginPath(); c.arc(x, y, 25 * s, 0, 2 * Math.PI); c.stroke()
                    } else {
                        c.fillStyle = "#0b1024"; dot(c, x, y, 9 * s)
                        c.strokeStyle = "rgba(255,255,255,0.5)"; c.lineWidth = 1.6; c.beginPath(); c.arc(x, y, 9 * s, 0, 2 * Math.PI); c.stroke()
                    }
                }
                c.restore()
            }
        }
        Repeater {
            model: j.rows
            Item {
                readonly property int p: j.seat(index)
                readonly property bool now: j.next !== null && modelData.id === j.next.id
                x: sky.px(index) - width / 2; y: sky.py(index) - height / 2
                width: 54 * sky.s; height: width
                Tap { anchors.fill: parent; ringRadius: width / 2; enabled: !modelData.locked; onClicked: sh.open("learn", modelData.id) }
                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: parent.height / 2 + (p === 0 || p === 1 || p === 6 ? 42 : p === 2 ? 44 : -34) * sky.s - size * 0.95
                    width: Math.min(implicitWidth, 112 * Math.max(1, sky.s)); elide: Text.ElideRight
                    text: modelData.title; size: 12; font.weight: now ? Font.DemiBold : Font.Normal
                    color: "#ffffff"; opacity: modelData.done || now ? 0.92 : 0.46
                }
            }
        }
    }
}
