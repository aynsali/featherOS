// Screen Time, laid out the way a tablet shows it: week or day, categories, most used, then the study that was done
// and the limits. The child can read everything here; the limits are changed only on the parent's dashboard.
import QtQuick
import QtQuick.Layouts
import "."

ColumnLayout {
    id: st
    spacing: 12
    property string span: "week"
    property int chosen: 6                 // the day picked in the week chart; 6 is today
    readonly property var cats: [["Study", Theme.ringReading], ["Create", Theme.accent], ["Play", Theme.lesson], ["Web", Theme.streak], ["Other", Theme.text3]]
    function cat(name) {
        var n = name.toLowerCase()
        if (n === "learn" || n === "academic" || n === "ilm" || n === "build" || n === "class" || n === "qur'an" || n === "english" || n === "arabic" || n === "typing") return 0
        if (n === "puzzles") return 2
        if (n === "code" || n === "notes" || n.indexOf("term") >= 0) return 1
        if (n === "arena" || n === "rewards" || n === "audio" || (S.settings.games || []).indexOf(n) >= 0) return 2
        if (n === "browser" || n === "feather-browser") return 3
        return 4
    }
    function icon(name) {
        var known = {"academic": "academic", "ilm": "ilm", "build": "build", "learn": "learn", "class": "learn", "qur'an": "quran", "arena": "arena", "rewards": "rewards", "code": "code", "notes": "notes", "browser": "browser",
                     "parent": "parent", "settings": "settings", "files": "files", "terminal": "terminal", "audio": "audio", "screen time": "screentime",
                     "english": "english", "arabic": "arabic", "typing": "typing", "puzzles": "puzzles"}
        var n = name.toLowerCase()
        return known[n] || (n.indexOf("term") >= 0 ? "terminal" : "program")
    }
    function mins(s) { return Math.floor(s / 60) * 60 }

    // Everything moves in whole minutes, so the window is redrawn only when a shown number changes.
    readonly property string daysText: {
        var out = []
        for (var i = 13; i >= 0; i--) {
            var at = M.now - i * 86400, key = Qt.formatDate(new Date(at * 1000), "yyyy-MM-dd"), old = S.days && S.days[key]
            var apps = i === 0 ? S.apps : old && old.apps, total = mins(i === 0 ? S.used : old ? old.used : 0)
            var parts = [0, 0, 0, 0, 0], list = []
            for (var name in (apps || {})) { var secs = mins(apps[name]); if (!secs) continue; parts[st.cat(name)] += secs; list.push({name: name, secs: secs}) }
            parts[4] += Math.max(0, total - parts.reduce(function (a, b) { return a + b }, 0))   // time no app was named for
            list.sort(function (a, b) { return b.secs - a.secs || a.name.localeCompare(b.name) })
            out.push({day: Theme.date(at, "ddd"), date: Theme.date(at, "d MMM"), total: total, parts: parts, apps: list})
        }
        return JSON.stringify(out)
    }
    readonly property var days: JSON.parse(daysText)
    readonly property var week: days.slice(7)
    readonly property string hoursText: {
        var out = []
        for (var h = 0; h < 24; h++) out.push(mins((S.hours || {})["" + h] || 0))
        return JSON.stringify(out)
    }
    readonly property var hours: JSON.parse(hoursText)
    function average(list) { var had = list.filter(function (d) { return d.total > 0 }); return had.length ? had.reduce(function (a, d) { return a + d.total }, 0) / had.length : 0 }
    readonly property real avg: average(week)
    readonly property real before: average(days.slice(0, 7))
    readonly property var picked: week[span === "day" ? 6 : chosen]
    readonly property var parts: {
        if (span === "day") return week[6].parts
        return [0, 1, 2, 3, 4].map(function (c) { return st.week.reduce(function (a, d) { return a + d.parts[c] }, 0) })
    }
    readonly property var used: {
        var sum = {}, list = span === "day" ? [week[6]] : week
        list.forEach(function (d) { d.apps.forEach(function (a) { sum[a.name] = (sum[a.name] || 0) + a.secs }) })
        return Object.keys(sum).map(function (k) { return {name: k, secs: sum[k]} }).sort(function (a, b) { return b.secs - a.secs || a.name.localeCompare(b.name) }).slice(0, 8)
    }

    // ---------- study ----------
    readonly property var studyRows: ["academic", "deeni", "extra"].map(function (kind) {
        var l = (S.lessons || []).filter(function (x) { return x.kind === kind }), v = l.filter(function (x) { return !!x.video })
        var got = (S.scores || []).filter(function (x) { return x.kind === kind && !x.pending })
        return {kind: kind, topics: l.length, done: l.filter(function (x) { return x.done }).length,
                classes: v.length, watched: v.filter(function (x) { return x.class_done }).length,
                spent: v.reduce(function (a, x) { return a + (x.class_spent || 0) }, 0),
                exams: got.length, mark: got.length ? Math.round(got.reduce(function (a, x) { return a + 100 * x.score / Math.max(1, x.total) }, 0) / got.length) : -1}
    })

    RowLayout {
        spacing: 12
        Item { Layout.fillWidth: true; implicitHeight: 1 }
        Tabs { list: [["week", "Week"], ["day", "Day"]]; current: st.span; onPicked: function (k) { st.span = k } }
    }

    Scroll {
        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: 12

        // ---------- the chart ----------
        Card {
            width: parent.width
            height: head.height + 36
            Column {
                id: head
                x: 20; y: 18
                width: parent.width - 40
                spacing: 10
                Muted { text: st.span === "day" ? "Today, " + st.week[6].date : "Daily average, last 7 days" }
                RowLayout {
                    width: parent.width
                    Label { text: Theme.hm(st.span === "day" ? st.week[6].total : st.avg); size: 34; tight: -0.035; font.weight: Font.DemiBold }
                    Item { Layout.fillWidth: true }
                    Muted {
                        wrapMode: Text.NoWrap
                        text: st.span === "day" ? Theme.hm(S.limit - st.week[6].total) + " left of " + Theme.hm(S.limit)
                              : st.before > 0 ? (st.avg >= st.before ? "Up " : "Down ") + Math.round(Math.abs(st.avg - st.before) / st.before * 100) + "% on the week before" : ""
                    }
                }
                Muted {
                    visible: st.span === "day" && S.day_max > S.limit
                    text: "Up to " + Theme.hm(S.day_max) + " with passes"
                }
                Muted {
                    visible: st.span === "day" && !!S.maxima && S.maxima.screen_week_left >= 0
                    text: visible ? Theme.hm(S.maxima.screen_week_left) + " left this week, which starts on Monday" : ""
                }
                // week: one bar a day, in category colours; press a day to read it
                Row {
                    visible: st.span === "week"
                    width: parent.width
                    Repeater {
                        model: st.week
                        Tap {
                            id: day
                            readonly property var d: modelData
                            readonly property real peak: st.week.reduce(function (m, x) { return Math.max(m, x.total) }, 3600)
                            width: head.width / 7; height: 140; ringRadius: 10
                            onClicked: st.chosen = index
                            Column {
                                anchors.bottom: parent.bottom; anchors.bottomMargin: 18
                                anchors.horizontalCenter: parent.horizontalCenter
                                opacity: st.chosen === index || day.hovered ? 1 : 0.55
                                Repeater {
                                    model: [4, 3, 2, 1, 0]
                                    Rectangle { width: Math.min(34, day.width - 12); height: 116 * day.d.parts[modelData] / day.peak; color: st.cats[modelData][1] }
                                }
                                Rectangle { visible: day.d.total === 0; width: Math.min(34, day.width - 12); height: 3; radius: 1; color: Theme.line2 }
                            }
                            Muted { anchors.bottom: parent.bottom; anchors.horizontalCenter: parent.horizontalCenter; text: day.d.day; size: 11; color: st.chosen === index ? Theme.text : Theme.text2 }
                        }
                    }
                }
                Muted { visible: st.span === "week"; text: st.week[st.chosen].day + " " + st.week[st.chosen].date + ": " + Theme.hm(st.week[st.chosen].total) }
                // day: one bar an hour
                Item {
                    visible: st.span === "day"
                    width: parent.width; height: 140
                    Repeater {
                        model: st.hours
                        Item {
                            x: index * head.width / 24; width: head.width / 24; height: 140
                            Rectangle { anchors.bottom: parent.bottom; anchors.bottomMargin: 18; anchors.horizontalCenter: parent.horizontalCenter; width: Math.max(3, parent.width - 6); height: modelData ? Math.max(3, 116 * modelData / 3600) : 2; radius: 2; color: modelData ? Theme.accent : Theme.line2 }
                            Muted { visible: index % 6 === 0; anchors.bottom: parent.bottom; text: ("0" + index).slice(-2) + ":00"; size: 11; wrapMode: Text.NoWrap }
                        }
                    }
                }
                Flow {
                    width: parent.width
                    spacing: 18
                    Repeater {
                        model: st.cats
                        Row {
                            spacing: 8
                            Rectangle { width: 10; height: 10; radius: 5; color: modelData[1]; anchors.verticalCenter: parent.verticalCenter }
                            Column {
                                Label { text: modelData[0]; size: 13; font.weight: Font.DemiBold }
                                Muted { text: Theme.hm(st.parts[index]); size: 12; wrapMode: Text.NoWrap }
                            }
                        }
                    }
                }
            }
        }

        // ---------- most used, and the limits ----------
        Item {
            id: pair
            width: parent.width
            readonly property bool side: width > 640
            height: side ? Math.max(most.wanted, rules.wanted) : most.wanted + 12 + rules.wanted
            Card {
                id: most
                width: pair.side ? Math.round((pair.width - 12) * 0.52) : pair.width
                height: pair.side ? pair.height : wanted
                readonly property real wanted: list.height + 36
                Column {
                    id: list
                    x: 20; y: 18
                    width: parent.width - 40
                    spacing: 10
                    Label { text: "Most used"; size: 16; font.weight: Font.DemiBold }
                    Muted { visible: st.used.length === 0; text: "Nothing yet." }
                    Repeater {
                        model: st.used
                        Item {
                            width: list.width; height: 34
                            Art { id: pic; size: 30; anchors.verticalCenter: parent.verticalCenter; source: Theme.img("app", st.icon(modelData.name)) }
                            Label { x: 42; y: 0; width: parent.width - 120; text: modelData.name === "Desktop" ? "Home screen" : modelData.name; size: 13; elide: Text.ElideRight }
                            Bar { x: 42; y: 23; width: Math.max(8, (parent.width - 120) * modelData.secs / Math.max(1, st.used[0].secs)); height: 6; value: 1; fill: st.cats[st.cat(modelData.name)][1]; slide: 0 }
                            Muted { anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; text: Theme.hm(modelData.secs); size: 12; wrapMode: Text.NoWrap }
                        }
                    }
                }
            }
            Card {
                id: rules
                x: pair.side ? most.width + 12 : 0
                y: pair.side ? 0 : most.wanted + 12
                width: pair.width - x
                height: pair.side ? pair.height : wanted
                readonly property real wanted: limits.height + 36
                Column {
                    id: limits
                    x: 20; y: 18
                    width: parent.width - 40
                    spacing: 8
                    Label { text: "Downtime and limits"; size: 16; font.weight: Font.DemiBold }
                    Group {
                        width: parent.width
                        Cell { width: parent.width; enabled: false; icon: "moon"; tile: "#5856d6"; title: "Downtime"; value: S.settings.bed_enabled ? S.settings.bed_on + " to " + S.settings.bed_off : "Off" }
                        Cell { width: parent.width; enabled: false; icon: "book"; tile: "#0a84ff"; title: "School days"; value: Theme.hm((S.settings.daily_minutes || 0) * 60) }
                        Cell { width: parent.width; enabled: false; icon: "sun"; tile: "#ff9500"; title: S.settings.weekend === "fri-sat" ? "Fri and Sat" : "Sat and Sun"; value: Theme.hm((S.settings.weekend_minutes || 0) * 60) }
                        Cell { width: parent.width; enabled: false; icon: "clock"; tile: "#1f7a68"; title: "Most in a day"; value: Theme.hm((S.settings.day_max || 240) * 60) }
                        Cell { width: parent.width; enabled: false; visible: S.settings.week_max > 0; icon: "clock"; tile: "#1f7a68"; title: "Most in a week"; value: Theme.hm((S.settings.week_max || 0) * 60) }
                        Cell { width: parent.width; enabled: false; icon: "play-fill"; tile: "#1462c2"; title: "Games, most"; value: Theme.hm((S.settings.game_day_max || 0) * 60) + " a day" + (S.settings.game_week_max > 0 ? ", " + Theme.hm(S.settings.game_week_max * 60) + " a week" : "") }
                        Cell { width: parent.width; enabled: false; icon: "lock"; tile: "#ff3b30"; title: "Stopped apps"; value: (S.settings.blocked || []).join(", ") || "None" }
                        Cell { width: parent.width; enabled: false; last: true; icon: "eye"; tile: "#34a853"; title: "Allowed sites"; value: (S.settings.allowed_sites || []).join(", ") || "None" }
                    }
                    Muted { width: parent.width; size: 12; text: "Your parent sets these on their dashboard." }
                }
            }
        }

        // ---------- study ----------
        Card {
            width: parent.width
            height: study.height + 36
            Column {
                id: study
                x: 20; y: 18
                width: parent.width - 40
                spacing: 10
                Label { text: "Study"; size: 16; font.weight: Font.DemiBold }
                Row {
                    width: parent.width
                    spacing: 10
                    Repeater {
                        model: st.studyRows
                        Rectangle {
                            width: (study.width - 20) / 3
                            height: kind.height + 24
                            radius: 18
                            color: Theme.s2
                            Column {
                                id: kind
                                x: 12; y: 12
                                width: parent.width - 24
                                spacing: 3
                                Row {
                                    spacing: 6
                                    Gl { size: 15; name: Theme.kinds[modelData.kind][0]; color: Theme.accent; anchors.verticalCenter: parent.verticalCenter }
                                    Label { text: Theme.kinds[modelData.kind][1]; size: 13; font.weight: Font.DemiBold }
                                }
                                Muted { width: parent.width; size: 12; text: modelData.topics ? modelData.done + " of " + modelData.topics + " topics done" : "No topics yet" }
                                Muted { visible: modelData.classes > 0; width: parent.width; size: 12; text: modelData.watched + " of " + modelData.classes + " classes watched" }
                                Muted { visible: modelData.spent > 0; width: parent.width; size: 12; text: Theme.hm(modelData.spent) + " in class" }
                                Muted { visible: modelData.exams > 0; width: parent.width; size: 12; text: "Exam average " + modelData.mark + "%" }
                            }
                        }
                    }
                }
                Label { text: "Exam scores"; size: 14; font.weight: Font.DemiBold; topPadding: 4 }
                Muted { visible: (S.scores || []).length === 0; text: "No exam taken yet." }
                Group {
                    visible: (S.scores || []).length > 0
                    width: parent.width
                    Repeater {
                        model: (S.scores || []).slice(0, 6)
                        Cell {
                            width: study.width; enabled: false; last: index === Math.min(6, S.scores.length) - 1
                            icon: "target"; tile: "#ff2d70"; title: modelData.title
                            sub: modelData.subject + " · took " + Theme.span(modelData.seconds) + " · " + Theme.date(modelData.at, "d MMM")
                            value: modelData.pending ? "To be marked" : modelData.score + " of " + modelData.total
                        }
                    }
                }
            }
        }
    }
}
