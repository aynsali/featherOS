// The island hangs from the top bezel and is one piece with it. Closed it is one line; open it is four tabs.
import QtQuick
import "."

Item {
    id: isl
    property bool open: false
    property string tab: "today"
    property string said: ""
    readonly property real edge: M.fs ? 0 : 12          // the bezel it grows from; full screen has none
    readonly property int count: (S.messages || []).filter(function (m) { return !m.read }).length
    readonly property var unread: (S.messages || []).filter(function (m) { return !m.read })[0]
    readonly property int remaining: S.limit - S.used
    readonly property string note: said || (M.quiet || M.maxed ? "" : unread ? unread.text : S.game_left ? "Game time: " + Theme.hm(S.game_left) + " left" : remaining <= 600 && remaining > 0 ? Theme.hm(remaining) + " of screen time left" : "")
    readonly property var tabs: [["today", "Today", "sun"], ["alerts", "Notifications", "bell"], ["music", "Music", "vol"], ["laptop", "Laptop", "cpu"]]
    readonly property int at: tab === "alerts" ? 1 : tab === "music" ? 2 : tab === "laptop" ? 3 : 0
    readonly property real openW: Math.min(700, width - 44)
    readonly property var pane: [todayPane, alertsPane, musicPane, laptopPane][at]

    function show(yes, which) {
        open = yes
        if (which) tab = which
        if (yes) { musicPane.load(); if (tab === "alerts") sh.call("read_messages", {}, function () {}) }
        else said = ""
    }
    function pick(key) {
        if (tab === key) return
        tab = key
        if (key === "alerts") sh.call("read_messages", {}, function () {})
        if (key === "music") musicPane.load()
    }
    Connections {
        target: sh
        function onNoted(text) { isl.said = text; forget.restart() }
        function onOpenIsland(tab) { isl.show(true, tab) }
        function onCloseIsland() { if (isl.open) isl.show(false) }
    }
    Timer { id: forget; interval: 6000; onTriggered: isl.said = "" }
    Timer { id: rest; interval: isl.open ? 450 : 140; onTriggered: if (!isl.open || !sh.pointerOn("island")) isl.show(!isl.open) }
    Timer { id: settle; interval: 550 }   // opening under a still pointer must not pick a tab
    onOpenChanged: if (open) settle.restart()

    // only what is drawn takes the pointer; the rest of the window lets clicks through
    function fit() { var roomy = body.height > edge + 40 || M.maxed; sh.islandShape(Math.ceil(body.width) + (roomy ? 60 : 40), Math.ceil(body.height) + (roomy ? 36 : 0)) }
    Connections { target: M; function onValueChanged(key) { if (key === "maxed") Qt.callLater(isl.fit) } }
    Component.onCompleted: Qt.callLater(fit)

    Shadow { x: body.x; y: body.y + isl.edge; width: body.width; height: body.height - isl.edge; r: body.r; visible: opacity > 0; opacity: isl.open || M.maxed ? 1 : 0; Behavior on opacity { NumberAnimation { duration: 260 } } }
    // the inside curves where it leaves the bezel
    Flare { x: body.x - 20; y: isl.edge; below: true }
    Flare { x: body.x + body.width; y: isl.edge; below: true; mirror: true }

    Panel {
        id: body
        x: Math.round((isl.width - width) / 2)
        r: isl.open ? 30 : 22; bl: true; br: true
        width: isl.open ? isl.openW : isl.note ? 420 : M.maxed ? Math.max(220, Math.min(360, appRow.implicitWidth + 56)) : 300
        // closed it reaches 34 px below the bezel, so it is no longer than that when there is no bezel
        height: isl.open ? isl.edge + 4 + 40 + 12 + isl.pane.implicitHeight + 12 : isl.edge + 34
        Behavior on r { NumberAnimation { duration: 300 } }
        Behavior on width { NumberAnimation { duration: 500; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
        Behavior on height { NumberAnimation { duration: 500; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
        onWidthChanged: Qt.callLater(isl.fit)
        onHeightChanged: Qt.callLater(isl.fit)
        clip: true

        // over a filled screen the window has the frame's colour too, so a hairline sets the island apart
        Rectangle { visible: M.maxed; y: -body.r - 1; width: parent.width; height: parent.height + body.r + 1; radius: body.r; color: "transparent"; border.width: 1; border.color: Theme.line2; antialiasing: true }
        HoverHandler { onHoveredChanged: hovered !== isl.open ? rest.restart() : rest.stop() }
        MouseArea { anchors.fill: parent; enabled: !isl.open; onClicked: { rest.stop(); isl.show(true) } }

        // ---------- the closed line ----------
        Item {
            width: parent.width
            height: isl.edge + 34
            opacity: isl.open ? 0 : 1
            visible: opacity > 0.01
            Behavior on opacity { SequentialAnimation { PauseAnimation { duration: isl.open ? 0 : 180 } NumberAnimation { duration: isl.open ? 80 : 160 } } }
            Item {
                anchors.fill: parent
                anchors.topMargin: isl.edge ? 3 : 0
                // the app that fills the screen
                Row {
                    id: appRow
                    visible: !isl.note && M.maxed
                    anchors.centerIn: parent
                    spacing: 8
                    Art { anchors.verticalCenter: parent.verticalCenter; size: 20; source: Theme.img("app", M.appId || "program") }
                    Label { anchors.verticalCenter: parent.verticalCenter; text: M.appName; size: 12.5; font.weight: Font.DemiBold; width: Math.min(implicitWidth, 260); elide: Text.ElideRight }
                }
                // what has just arrived
                Row {
                    visible: !!isl.note
                    anchors.centerIn: parent
                    spacing: 9
                    Gl { anchors.verticalCenter: parent.verticalCenter; size: 14; name: "bell"; color: Theme.accent }
                    Label { anchors.verticalCenter: parent.verticalCenter; width: Math.min(implicitWidth, body.width - 90); elide: Text.ElideRight; size: 12.5; font.weight: Font.DemiBold; text: isl.note }
                    Rectangle {
                        visible: isl.count > 0
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.max(17, n.width + 8); height: 17; radius: 8.5; color: Theme.lesson
                        Label { id: n; anchors.centerIn: parent; text: isl.count; size: 10; font.weight: Font.Bold; color: "#ffffff" }
                    }
                }
                // otherwise the time left and the date
                Row {
                    visible: !isl.note && !M.maxed
                    anchors.centerIn: parent
                    spacing: 12
                    Row {
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 7
                        Gl { anchors.verticalCenter: parent.verticalCenter; size: 14; name: "clock"; color: Theme.accent }
                        Label { anchors.verticalCenter: parent.verticalCenter; text: Theme.hm(isl.remaining) + " left"; size: 12.5; font.weight: Font.DemiBold }
                    }
                    Row {   // small bars while music plays
                        visible: !!M.track && !M.paused
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 2
                        height: 12
                        Repeater {
                            model: [9, 12, 7, 11]
                            Rectangle { width: 2.5; radius: 1.25; height: modelData; anchors.bottom: parent.bottom; color: Theme.accent }
                        }
                    }
                    Label { anchors.verticalCenter: parent.verticalCenter; text: Theme.date(M.now, "ddd d MMM"); size: 12.5; color: Theme.text2 }
                    Gl { anchors.verticalCenter: parent.verticalCenter; size: 11; name: "down"; color: Theme.text3 }
                }
            }
        }

        // ---------- open ----------
        Item {
            x: Math.round((parent.width - width) / 2)
            y: isl.edge + 4
            width: isl.openW - 24
            height: parent.height - y
            opacity: isl.open ? 1 : 0
            visible: opacity > 0.01
            Behavior on opacity { NumberAnimation { duration: 220 } }

            Row {
                Repeater {
                    model: isl.tabs
                    Tap {
                        width: (isl.openW - 24) / 4; height: 40; ringRadius: 12
                        readonly property bool now: isl.tab === modelData[0]
                        onClicked: isl.pick(modelData[0])
                        onEntered: if (!settle.running) isl.pick(modelData[0])
                        Row {
                            anchors.centerIn: parent
                            spacing: 8
                            Gl { anchors.verticalCenter: parent.verticalCenter; size: 14; name: modelData[2]; color: word.color }
                            Label { id: word; anchors.verticalCenter: parent.verticalCenter; text: modelData[1]; size: 13; font.weight: Font.DemiBold; color: parent.parent.now ? Theme.accent : Theme.text2; Behavior on color { ColorAnimation { duration: 200 } } }
                        }
                    }
                }
            }
            Rectangle { y: 40; width: parent.width; height: 1; color: Theme.line }
            Rectangle {   // the ink under the chosen tab
                y: 38; width: 64; height: 3; radius: 1.5; color: Theme.accent
                x: (isl.openW - 24) / 4 * (isl.at + 0.5) - 32
                Behavior on x { NumberAnimation { duration: 450; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
            }
            Item {
                y: 52
                width: parent.width
                height: parent.height - y
                clip: true
                Item {
                    id: track
                    property real w: isl.openW - 24
                    x: -isl.at * (w + 12)
                    Behavior on x { enabled: isl.open; NumberAnimation { duration: 500; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
                    IslandToday { id: todayPane; width: track.w; height: implicitHeight; onOpen: function (id) { isl.show(false); sh.open("learn", id) } }
                    IslandAlerts { id: alertsPane; x: track.w + 12; width: track.w; height: implicitHeight }
                    IslandMusic { id: musicPane; x: 2 * (track.w + 12); width: track.w; height: implicitHeight }
                    IslandLaptop { id: laptopPane; x: 3 * (track.w + 12); width: track.w; height: implicitHeight; live: isl.open && isl.tab === "laptop" }
                }
            }
        }
    }
}
