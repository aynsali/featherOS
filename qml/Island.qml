import QtQuick
import "."

Item {
    id: isl
    property bool open: false
    property string tab: "today"
    property string said: ""
    readonly property real edge: M.fs ? 0 : 12
    readonly property int count: (S.messages || []).filter(function (m) { return !m.read }).length
    readonly property int remaining: S.limit - S.used
    readonly property var unread: (S.messages || []).filter(function (m) { return !m.read })[0]
    readonly property string note: said || (unread ? unread.text : S.game_left ? "Game time: " + Theme.hm(S.game_left) + " left" : remaining <= 600 && remaining > 0 ? Theme.hm(remaining) + " of screen time left" : "")

    function show(yes, which) {
        if (yes) sh.islandSize(true)
        else shrunk.restart()  // the window stays big until the panel is back up
        open = yes
        if (which) tab = which
        if (yes && tab === "alerts") sh.call("read_messages", {}, function () {})
        if (!yes) said = ""
    }
    Connections {
        target: sh
        function onNoted(text) { isl.said = text; forget.restart() }
        function onOpenIsland(tab) { isl.show(true, tab) }
    }
    Timer { id: shrunk; interval: 330; onTriggered: if (!isl.open) sh.islandSize(false) }
    Timer { id: forget; interval: 6000; onTriggered: isl.said = "" }
    Timer { id: rest; interval: isl.open ? 450 : 140; onTriggered: isl.show(!isl.open) }

    // the curves where it meets the bezel, and its shadow below the bezel when open
    Item {
        y: isl.edge
        width: parent.width
        height: parent.height - y
        clip: true
        Shadow { x: body.x; y: -isl.edge; width: body.width; height: body.height; r: body.r; visible: isl.open }
    }
    Flare { x: body.x - 20; y: isl.edge; below: true }
    Flare { x: body.x + body.width; y: isl.edge; below: true; mirror: true }

    Panel {
        id: body
        anchors.horizontalCenter: parent.horizontalCenter
        r: isl.open ? 30 : 22; bl: true; br: true
        width: isl.open ? isl.width - 40 : isl.note ? 420 : 300
        // only as tall as the tab being shown
        height: isl.open ? Math.min(isl.height, isl.edge + 58 + (isl.tab === "today" ? todayList.height : alertList.height)) : 46
        Behavior on width { NumberAnimation { duration: 260; easing.type: Easing.OutCubic } }
        Behavior on height { NumberAnimation { duration: 300; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.ease } }
        clip: true

        HoverHandler {
            onHoveredChanged: hovered !== isl.open ? rest.restart() : rest.stop()
        }
        MouseArea { anchors.fill: parent; enabled: !isl.open; onClicked: { rest.stop(); isl.show(true) } }

        // one line under the bezel: the time, or what has just arrived
        Item {
            width: parent.width
            height: 46
            opacity: isl.open ? 0 : 1
            visible: opacity > 0.01
            Behavior on opacity { SequentialAnimation { PauseAnimation { duration: isl.open ? 0 : 200 } NumberAnimation { duration: isl.open ? 60 : 160 } } }
            Row {
                id: line
                anchors.horizontalCenter: parent.horizontalCenter
                y: 6 + (40 - height) / 2
                spacing: 9
                Gl { visible: !!isl.note; anchors.verticalCenter: parent.verticalCenter; size: 15; name: "bell"; color: Theme.accent }
                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.min(implicitWidth, body.width - 90)
                    elide: Text.ElideRight
                    size: 13
                    font.weight: Font.DemiBold
                    text: isl.note || Theme.time(M.now) + " · " + Theme.hm(isl.remaining) + " left"
                }
                Rectangle {
                    visible: !!isl.note && isl.count > 0
                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.max(18, n.width + 8); height: 18; radius: 9; color: Theme.lesson
                    Label { id: n; anchors.centerIn: parent; text: isl.count; size: 10; font.weight: Font.Bold }
                }
            }
        }

        Item {
            opacity: isl.open ? 1 : 0
            visible: opacity > 0.01
            Behavior on opacity { NumberAnimation { duration: 200 } }
            anchors.fill: parent
            anchors.margins: 14
            anchors.topMargin: isl.edge + 4
            Tabs {
                id: tabs
                anchors.horizontalCenter: parent.horizontalCenter
                hover: true
                list: [["today", "Today", "sun"], ["alerts", "Notifications", "bell"]]
                current: isl.tab
                onPicked: function (key) { if (isl.tab === key) return; isl.tab = key; if (key === "alerts") sh.call("read_messages", {}, function () {}) }
            }
            Item {
                anchors.top: tabs.bottom
                anchors.topMargin: 10
                anchors.bottom: parent.bottom
                width: parent.width
                clip: true
                Row {
                    id: track
                    height: parent.height
                    x: isl.tab === "today" ? 0 : -parent.width
                    Behavior on x { NumberAnimation { duration: 500; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
                    Scroll {
                        width: track.parent.width
                        height: track.height
                        Column {
                            id: todayList
                            width: parent.width
                            spacing: 10
                            Note { icon: "clock"; title: Theme.date(M.now, "dddd d MMMM"); sub: Theme.hm(S.used) + " used today, " + Theme.hm(isl.remaining) + " left" }
                            Note {
                                readonly property var next: Theme.nextLesson()
                                icon: "book"; title: next ? next.title : "All lessons done"; sub: "Next lesson"; button: "Open"
                                onPressed: { isl.show(false); sh.open("learn") }
                            }
                            Note { visible: S.settings.bed_enabled; icon: "moon"; title: "Bedtime lock at " + S.settings.bed_on }
                        }
                    }
                    Scroll {
                        width: track.parent.width
                        height: track.height
                        Column {
                            id: alertList
                            width: parent.width
                            spacing: 10
                            Note { visible: S.ready.length > 0; coin: true; title: "Reward ready"; button: "Claim"; onPressed: Theme.claim() }
                            Repeater {
                                model: (S.messages || []).slice(0, 8)
                                Note { icon: modelData.kind === "parent" ? "shield" : "bell"; title: modelData.text; sub: Theme.ago(modelData.at) }
                            }
                            Muted { visible: (S.messages || []).length === 0; text: "No notifications." }
                        }
                    }
                }
            }
        }
    }
}
