// The shelf: launcher and desks on the left, apps in the middle, the date and status on the right.
import QtQuick
import "."

Rectangle {
    id: shelf
    color: Theme.frame
    readonly property var pinned: ["browser", "files", "academic", "ilm", "build", "english", "arabic", "typing", "rewards", "games", "puzzles", "settings"]
        .filter(function (id) { return !!Theme.apps[id] })
    readonly property var apps: pinned.concat((M.running || []).filter(function (id) { return shelf.pinned.indexOf(id) < 0 }))
    readonly property int unread: (S.messages || []).filter(function (m) { return !m.read }).length
    readonly property int remaining: S.limit - S.used

    // a press passed on by an open panel, which was holding the pointer
    function pressAt(x, y) {
        function find(item) {
            for (var i = item.children.length - 1; i >= 0; i--) {
                var c = item.children[i]
                if (!c.visible) continue
                var p = c.mapFromItem(shelf, x, y)
                if (c.hit === true && c.contains(p)) return c
                var deeper = find(c)
                if (deeper) return deeper
            }
            return null
        }
        var t = find(shelf)
        if (t) t.clicked()
    }

    component Pill: Tap {
        id: pill
        property bool hit: true
        property bool on: false
        default property alias items: inner.data
        height: 40
        width: inner.width + 24
        ringRadius: 20
        Rectangle {
            anchors.fill: parent; radius: 20
            color: pill.on ? Theme.accent : Theme.s2
            Rectangle { anchors.fill: parent; radius: 20; color: Theme.text; opacity: pill.pressed ? 0.12 : pill.hovered ? 0.08 : 0 }
        }
        Row { id: inner; anchors.centerIn: parent; spacing: 7 }
    }

    Row {
        id: left
        x: 8; anchors.verticalCenter: parent.verticalCenter
        spacing: 8
        Pill {
            width: 40
            on: M.panel === "launcher"
            onClicked: sh.panel("launcher")
            Gl { size: 20; name: "feather"; color: M.panel === "launcher" ? Theme.accentText : Theme.accent }
        }
        // the four desks
        Rectangle {
            width: desks.width + 8; height: 40; radius: 20; color: Theme.s1
            Row {
                id: desks
                x: 4; anchors.verticalCenter: parent.verticalCenter
                Repeater {
                    model: Theme.spaces
                    Tap {
                        property bool hit: true
                        width: M.ws === index ? Math.max(56, word.implicitWidth + 38) : 32; height: 32; ringRadius: 16
                        onClicked: sh.workspace(index)
                        Behavior on width { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
                        Rectangle { anchors.fill: parent; radius: 16; color: M.ws === index ? Theme.tonal : parent.hovered ? Theme.s3 : "transparent" }
                        Row {
                            anchors.centerIn: parent; spacing: 6
                            Gl { anchors.verticalCenter: parent.verticalCenter; size: 16; name: modelData[0]; color: M.ws === index ? Theme.tonalText : Theme.text2 }
                            Label { id: word; visible: M.ws === index; anchors.verticalCenter: parent.verticalCenter; text: modelData[1]; size: 12; font.weight: Font.Medium; color: Theme.tonalText }
                        }
                    }
                }
            }
        }
    }

    Row {
        id: middle
        readonly property real cell: Math.max(38, Math.min(48, Math.floor((right.x - left.width - 32) / Math.max(1, shelf.apps.length))))
        x: Math.round(Math.max(left.x + left.width + 12, Math.min((shelf.width - width) / 2, right.x - width - 12)))
        anchors.verticalCenter: parent.verticalCenter
        Repeater {
            model: shelf.apps
            Tap {
                property bool hit: true
                readonly property bool running: (M.running || []).indexOf(modelData) >= 0
                readonly property bool front: M.front === modelData
                width: middle.cell; height: 48; ringRadius: 14
                onClicked: sh.shelfApp(modelData)
                Rectangle { anchors.centerIn: parent; width: parent.width - 4; height: 44; radius: 14; color: parent.front ? Theme.tonal : parent.hovered ? Theme.s2 : "transparent" }
                Art { anchors.centerIn: parent; anchors.verticalCenterOffset: -1; size: Math.min(32, middle.cell - 10); source: Theme.img("app", modelData) }
                Rectangle { visible: parent.running; anchors.horizontalCenter: parent.horizontalCenter; anchors.bottom: parent.bottom; anchors.bottomMargin: 0; width: parent.front ? 14 : 5; height: 3; radius: 1.5; color: parent.front ? Theme.accent : Theme.text2 }
            }
        }
    }

    Row {
        id: right
        anchors.right: parent.right; anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        spacing: 6
        Pill {
            visible: shelf.remaining <= 900 && shelf.remaining > 0
            onClicked: sh.open("screentime")
            Gl { anchors.verticalCenter: parent.verticalCenter; size: 14; name: "clock"; color: Theme.lesson }
            Label { anchors.verticalCenter: parent.verticalCenter; text: Theme.hm(shelf.remaining) + " left"; size: 13; font.weight: Font.Medium; color: Theme.lesson }
        }
        Pill {
            visible: shelf.unread > 0
            width: 40
            onClicked: sh.panel("calendar")
            Label { text: shelf.unread > 9 ? "9+" : shelf.unread; size: 13; font.weight: Font.Bold; color: Theme.accent }
        }
        Pill {
            on: M.panel === "calendar"
            onClicked: sh.panel("calendar")
            Label { text: Theme.date(M.now, "d MMM"); size: 13; font.weight: Font.Medium; color: M.panel === "calendar" ? Theme.accentText : Theme.text }
        }
        Pill {
            id: status
            on: M.panel === "quick"
            readonly property color ink: on ? Theme.accentText : Theme.text
            onClicked: sh.panel("quick")
            Gl { visible: S.parent_online === true; anchors.verticalCenter: parent.verticalCenter; size: 15; name: "eye"; color: status.on ? status.ink : Theme.lesson }
            Gl { visible: M.quiet; anchors.verticalCenter: parent.verticalCenter; size: 15; name: "dnd"; color: status.ink }
            Label { anchors.verticalCenter: parent.verticalCenter; text: Theme.time(M.now); size: 14; font.weight: Font.Medium; color: status.ink }
            Item {
                width: 16; height: 16; anchors.verticalCenter: parent.verticalCenter
                Gl { anchors.fill: parent; size: 16; name: "wifi"; color: status.ink; opacity: M.net === "wifi" ? 1 : 0.3 }
                Rectangle { visible: M.net !== "wifi"; anchors.centerIn: parent; width: 19; height: 2; radius: 1; rotation: -45; color: status.ink; antialiasing: true }
            }
            Item {   // the battery, filled to its level
                visible: M.batt >= 0
                width: 10; height: 16; anchors.verticalCenter: parent.verticalCenter
                Rectangle { x: 3; width: 4; height: 2; color: status.ink }
                Rectangle { y: 2; width: 10; height: 14; radius: 2; color: "transparent"; border.width: 1.5; border.color: status.ink }
                Rectangle { x: 2; width: 6; height: Math.round(10 * Math.max(0, M.batt) / 100); y: 14 - height; color: M.charging ? Theme.ringLessons : M.batt <= 15 ? Theme.lesson : status.ink }
            }
        }
    }
}
