// A cheer for something earned, over the whole screen. Three strengths: a banner, a card, the whole screen.
// featherd queues them, so each is seen once; the desktop never shows one over a lesson, a test or a game.
import QtQuick
import "."

Item {
    id: m
    focus: true
    readonly property var queue: S.moments || []
    readonly property var head: queue.length ? queue[0] : null
    property var shown: null
    readonly property int strength: shown ? shown.strength : 2
    readonly property string kind: shown ? shown.kind : ""
    readonly property bool banner: strength <= 1
    readonly property var colour: Reward.of(kind === "boost" ? "boost" : kind === "rank" || kind === "level" || kind === "badge" ? "xp" : kind === "league" ? "league"
        : kind === "gift" ? "token" : kind === "season" ? "season" : kind === "ultimate" ? "ultimate" : kind === "chapter" ? "done" : "coin")
    property real t: 1          // 0 to 1: the entrance
    // each league has its own metal, none of them purple (the same order as the drawn cups)
    readonly property var leagueLight: ["f0b887", "dfe8f4", "ffd257", "7fb8ff", "6fe3a0", "ff8a8a", "5fe0d0", "ffb347", "b8c9de", "bfefff"]

    function next() {
        if (!shown) return
        if (kind === "season") Theme.act("recap_seen", {})
        Theme.act("moment_seen", {id: shown.id})
    }
    function skipAll() { Theme.act("recap_seen", {}); Theme.act("moment_seen", {all: true}) }
    function take() {
        if (!head || (shown && shown.id === head.id)) return
        shown = head
        intro.restart()
        if (kind === "season") away.stop(); else away.restart()
    }
    onHeadChanged: take()
    Component.onCompleted: { take(); forceActiveFocus() }
    Keys.onPressed: function (e) { e.accepted = true; if (!e.isAutoRepeat && m.t > 0.5) m.next() }
    NumberAnimation { id: intro; target: m; property: "t"; from: 0; to: 1; duration: Reward.calm ? 200 : 700; easing.type: Easing.Linear }
    Timer { id: away; interval: m.banner ? 2400 : m.strength === 2 ? 3200 : 4000; onTriggered: m.next() }
    function ease(x) { x = Math.max(0, Math.min(1, x)); return 1 - (1 - x) * (1 - x) * (1 - x) }
    function spring(x) { x = Math.max(0, Math.min(1, x)); var p = x - 1; return 1 + p * p * (2.7 * p + 1.7) }

    // ---------- the banner ----------
    Rectangle {
        visible: m.banner && m.shown !== null
        anchors.fill: parent; radius: 24; color: Reward.surface.card; border.width: 2; border.color: m.colour.line
        MouseArea { anchors.fill: parent; onClicked: m.next() }
        Rectangle { x: 14; anchors.verticalCenter: parent.verticalCenter; width: 64; height: 64; radius: 32; color: m.colour.fill
            Label { anchors.centerIn: parent; visible: m.kind === "boost"; text: "2x"; size: 24; font.weight: Font.Bold; color: m.colour.onFill }
            Gl { anchors.centerIn: parent; visible: m.kind !== "boost"; size: 30; name: "star"; color: m.colour.onFill } }
        Column {
            x: 94; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 112; spacing: 2
            Label { width: parent.width; text: m.shown ? m.shown.title : ""; size: 18; font.weight: Font.Bold; color: Reward.surface.text; elide: Text.ElideRight }
            Label { width: parent.width; text: m.shown ? m.shown.line : ""; size: 12; color: Reward.surface.text2; wrapMode: Text.WordWrap; maximumLineCount: 2; elide: Text.ElideRight }
        }
    }

    // ---------- the card and the whole screen ----------
    Item {
        anchors.fill: parent
        visible: !m.banner && m.shown !== null
        Rectangle { anchors.fill: parent; color: Reward.surface.bg; opacity: !M.composited ? 1 : m.strength === 3 ? 0.97 : 0.92 }
        MouseArea { anchors.fill: parent; hoverEnabled: true; onClicked: if (m.t > 0.5) m.next() }
        Image {   // light behind the biggest ones
            visible: m.strength === 3
            readonly property real side: Math.min(parent.width, parent.height) * 1.1
            width: side; height: side; sourceSize: Qt.size(560, 560)
            x: (parent.width - side) / 2; y: parent.height * 0.36 - side / 2
            source: visible ? Theme.img("rays", m.kind === "league" ? m.leagueLight[m.shown.art % 10] : "ffd257") : ""
            opacity: 0.55 * m.ease(m.t * 2); scale: 0.4 + 0.6 * m.ease(m.t * 1.5)
            RotationAnimation on rotation { running: m.visible && m.strength === 3 && !Reward.calm; from: 0; to: 360; duration: 24000; loops: Animation.Infinite }
        }
        Repeater {   // confetti, thrown once
            model: Reward.calm || m.banner ? 0 : m.strength === 3 ? 44 : 22
            Rectangle {
                required property int index
                readonly property real a: index * 2.39996
                readonly property real far: 150 + (index * 53) % (m.strength === 3 ? 360 : 240)
                property real fall: 0
                x: m.width / 2 + Math.cos(a) * far * m.ease(m.t * 1.4) - 5
                y: m.height * 0.36 + Math.sin(a) * far * 0.6 * m.ease(m.t * 1.4) + fall
                width: 8 + index % 3 * 3; height: index % 2 ? 9 : 14; radius: index % 2 ? 4 : 2
                rotation: index * 40 + fall * 1.6
                readonly property bool overWords: Math.abs(x - m.width / 2) < 340 && y > words.y + 196 && y < words.y + words.height + 8
                opacity: overWords ? 0 : 1 - Math.max(0, fall - 140) / 120
                color: ["#ffc94d", "#ff6f91", "#6fd3ff", "#7ee787", "#c9a7ff"][index % 5]
                NumberAnimation on fall { id: drop; running: false; from: 0; to: 260; duration: 2600; easing.type: Easing.InQuad }
                Connections { target: intro; function onStarted() { drop.restart() } }
                Component.onCompleted: drop.restart()
            }
        }
        Column {
            id: words
            width: Math.min(620, parent.width - 60); anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height * 0.36 - 100
            spacing: 14
            Item {
                width: parent.width; height: 200
                scale: Reward.calm ? 1 : m.spring(m.t * 1.3); opacity: m.ease(m.t * 3)
                Image {
                    visible: m.kind === "rank" || m.kind === "season"
                    anchors.centerIn: parent; width: 190; height: 190; sourceSize: Qt.size(190, 190)
                    source: visible ? Theme.img("rankmedal", "" + m.shown.art) : ""
                }
                BadgeFrame {
                    visible: m.kind === "badge" || m.kind === "ultimate"
                    anchors.centerIn: parent; size: 180; steps: 3
                    material: m.kind === "ultimate" ? "ultimate" : ["bronze", "silver", "gold", "sapphire", "emerald", "diamond"][Math.max(0, Math.min(5, (m.shown ? m.shown.art : 1) - 1))]
                }
                Image {
                    readonly property string what: m.kind === "league" ? "cup" : m.kind === "chapter" ? "book" : m.kind === "gift" ? "gift" : ""
                    visible: what !== ""
                    anchors.centerIn: parent; width: 196; height: 196; sourceSize: Qt.size(196, 196)
                    source: visible ? Theme.img("prize", what, "" + (m.shown ? m.shown.art : 0)) : ""
                }
                Rectangle {
                    visible: ["rank", "season", "badge", "ultimate", "league", "chapter", "gift"].indexOf(m.kind) < 0
                    anchors.centerIn: parent; width: 176; height: 176; radius: 88; color: m.colour.fill; border.width: 8; border.color: m.colour.line
                    Label { anchors.centerIn: parent; visible: m.kind === "level"; text: m.shown ? m.shown.art : ""; size: 76; font.weight: Font.Bold; color: m.colour.onFill }
                    Label { anchors.centerIn: parent; visible: m.kind === "boost"; text: "2x"; size: 68; font.weight: Font.Bold; color: m.colour.onFill }
                    Gl { anchors.centerIn: parent; visible: m.kind !== "level" && m.kind !== "boost"; size: 92; color: m.colour.onFill
                        name: "star" }
                }
            }
            Label { width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; text: m.shown ? m.shown.title : ""; size: m.strength === 3 ? 38 : 30; font.weight: Font.Bold; color: Reward.surface.text
                opacity: m.ease(m.t * 2 - 0.4); transform: Translate { y: (1 - m.ease(m.t * 2 - 0.4)) * 24 } }
            Label { width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; text: m.shown ? m.shown.line : ""; size: 16; color: Reward.surface.text2
                opacity: m.ease(m.t * 2 - 0.7) }
            Item { width: 1; height: 6 }
            GameButton {
                anchors.horizontalCenter: parent.horizontalCenter
                opacity: m.ease(m.t * 2 - 1)
                meaning: m.kind === "gift" || m.kind === "chapter" ? "done" : "xp"
                label: m.kind === "season" ? "Start the new season" : "Continue"
                onClicked: m.next()
            }
        }
        Tap {
            visible: m.queue.length > 1
            anchors.right: parent.right; anchors.rightMargin: 28; anchors.top: parent.top; anchors.topMargin: 24
            width: skip.implicitWidth + 36; height: 40
            Rectangle { anchors.fill: parent; radius: 20; color: Reward.surface.raised; border.width: 1; border.color: Reward.surface.line }
            Label { id: skip; anchors.centerIn: parent; text: "Skip all (" + m.queue.length + ")"; size: 13; font.weight: Font.DemiBold; color: Reward.surface.text }
            onClicked: m.skipAll()
        }
    }
}
