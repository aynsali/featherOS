// The end of a puzzle: a drawing, a headline that fits, one line on what was earned, and up to three cards that
// arrive one after the other and count up. It takes plain values in `show`, so the shared end screen of every
// app (ResultScreen in FeatherUI, once that exists) can take its place: see NOTES.md.
import QtQuick
import FeatherUI 1.0

FocusScope {
    id: end
    property var game: null
    readonly property var r: game && game.result ? game.result : null
    readonly property var show: {
        if (!r) return {head: "", line: "", cards: [], big: false}
        var usual = game.kind.usual, alone = r.hints === 0, cards = []
        var head = !r.counted ? "Solved again!" : r.all ? "All three solved!" : r.best ? "New best time!" : alone && r.seconds <= usual ? "Fast and right!" : alone ? "Solved on your own!" : "Solved!"
        if (r.xp > 0) cards.push({tone: "xp", name: "XP", pic: "star", value: r.xp, kind: "plus", word: "earned"})
        cards.push({tone: "token", name: "Time", pic: "watch", value: r.seconds, kind: "clock", word: r.best ? "new best" : alone && r.seconds <= usual ? "speedy" : "steady"})
        if (r.run > 0) cards.push({tone: "streak", name: "In a row", pic: "flame", value: r.run, kind: "", word: r.run === 1 ? "day" : "days"})
        else cards.push({tone: "done", name: "Hints", pic: "lamp", value: r.hints, kind: "", word: alone ? "all your own" : r.hints === 1 ? "used" : "used"})
        return {head: head, cards: cards, big: r.all || r.best,
                line: !r.counted ? "This one was for fun. Today's reward is already yours." : r.coins ? Theme.coinWords(r.coins) + " coins are waiting for you to claim." : ""}
    }
    readonly property string next: game ? game.nextOpen() : ""
    property int step: 0              // how many cards have arrived
    function go() { step = 0; if (Reward.calm) step = 3; else { arrive.restart(); walk.restart() } }
    Timer { id: walk; interval: 190; repeat: true; triggeredOnStart: false; onTriggered: { end.step++; if (end.step >= 3) stop() } }
    Keys.onPressed: function (e) {
        if (e.key === Qt.Key_Return || e.key === Qt.Key_Enter || e.key === Qt.Key_Space) { e.accepted = true; main.clicked() }
        else if (e.key === Qt.Key_Escape) { e.accepted = true; end.game.leave() }
    }

    Rectangle { anchors.fill: parent; anchors.margins: 1; radius: 16; color: Theme.s1 }
    MouseArea { anchors.fill: parent; hoverEnabled: true }

    Column {
        id: middle
        anchors.centerIn: parent
        spacing: 0
        width: Math.min(620, parent.width - 40)
        Item {
            width: parent.width; height: 168
            PuzzlePic { visible: end.show.big; anchors.centerIn: picture; size: 300; name: "rays"; opacity: Theme.light ? 1 : 0.8 }
            Item {
                id: picture
                anchors.horizontalCenter: parent.horizontalCenter; y: 0; width: 156; height: 156
                Rectangle { anchors.fill: parent; radius: 78; color: "#ffffff" }
                PuzzlePic { anchors.centerIn: parent; size: 148; name: end.game ? "logo-" + end.game.kind.id : "" }
            }
        }
        Item { width: 1; height: 14 }
        Label { width: parent.width; horizontalAlignment: Text.AlignHCenter; text: end.show.head; size: 36; font.weight: Font.Bold; tight: -0.015; color: Reward.coin.bar }
        Item { width: 1; height: 6 }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter; spacing: 8
            Image { visible: !!end.r && !!end.r.coins; anchors.verticalCenter: parent.verticalCenter; width: 22; height: 22; sourceSize: Qt.size(22, 22); source: Theme.img("coin", "b") }
            Muted { anchors.verticalCenter: parent.verticalCenter; text: end.show.line; size: 15; wrapMode: Text.NoWrap }
        }
        Item { width: 1; height: 24 }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter; spacing: 16
            Repeater {
                model: end.show.cards
                Item {
                    id: card
                    required property var modelData
                    required property int index
                    readonly property var c: Reward.of(modelData.tone)
                    readonly property bool here: end.step > index
                    property real count: 0
                    width: 168; height: 136
                    opacity: here ? 1 : 0
                    scale: here ? 1 : 0.8
                    Behavior on opacity { enabled: !Reward.calm; NumberAnimation { duration: 140 } }
                    Behavior on scale { enabled: !Reward.calm; NumberAnimation { duration: 260; easing.type: Easing.OutBack; easing.overshoot: 2 } }
                    onHereChanged: if (here) { if (Reward.calm) count = modelData.value; else { up.restart(); shine.restart() } }
                    Component.onCompleted: if (here) count = modelData.value
                    NumberAnimation { id: up; target: card; property: "count"; from: 0; to: card.modelData.value; duration: 520; easing.type: Easing.OutCubic }
                    Rectangle { width: parent.width; height: 72; radius: 24; color: card.c.fill }
                    Label { width: parent.width; y: 9; horizontalAlignment: Text.AlignHCenter; text: card.modelData.name; size: 15; font.weight: Font.Bold; color: card.c.onFill }
                    Item {   // a light crosses the header once
                        x: 14; y: 3; width: parent.width - 28; height: 32; clip: true
                        Rectangle { id: light; x: -40; y: -12; width: 22; height: 60; rotation: 20; color: "#ffffff"; opacity: 0.5; antialiasing: true }
                        NumberAnimation { id: shine; target: light; property: "x"; from: -40; to: 170; duration: 620; easing.type: Easing.InOutQuad }
                    }
                    Rectangle {
                        y: 37; width: parent.width; height: parent.height - 37; radius: 24; color: Theme.light ? "#ffffff" : Theme.s2
                        Row {
                            anchors.horizontalCenter: parent.horizontalCenter; y: 14; spacing: 9
                            PuzzlePic { visible: card.modelData.pic !== "flame"; anchors.verticalCenter: parent.verticalCenter; size: 34; name: card.modelData.pic === "flame" ? "" : card.modelData.pic }
                            Image { visible: card.modelData.pic === "flame"; anchors.verticalCenter: parent.verticalCenter; width: 32; height: 35; sourceSize: Qt.size(32, 35); source: visible ? Theme.img("flame", card.modelData.value >= 7 ? "2" : "1", "all") : "" }
                            Label {
                                anchors.verticalCenter: parent.verticalCenter
                                readonly property int v: Math.round(card.count)
                                text: (card.modelData.kind === "plus" ? "+" : "") + (card.modelData.kind === "clock" && end.game ? end.game.clock(v) : v)
                                size: 29; font.weight: Font.Bold; color: card.c.bar
                            }
                        }
                        Label { width: parent.width; y: 60; horizontalAlignment: Text.AlignHCenter; text: card.modelData.word; size: 13; font.weight: Font.DemiBold; color: Theme.text2 }
                    }
                }
            }
        }
        Item { width: 1; height: 30 }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter; spacing: 14
            Cta { anchors.verticalCenter: parent.verticalCenter; ghost: true; label: end.next ? "All puzzles" : "See the board"; onClicked: if (end.next) end.game.leave(); else end.game.result = null }
            GameButton {
                id: main
                meaning: "done"; icon: end.next ? "play" : "check"; implicitWidth: 240
                label: end.next ? "Next: " + end.game.kinds.filter(function (k) { return k.id === end.next })[0].title : "All puzzles"
                onClicked: { if (end.next && end.game.allowed) end.game.start(end.next); else end.game.leave() }
            }
        }
    }
    ParallelAnimation {
        id: arrive
        NumberAnimation { target: end; property: "opacity"; from: 0; to: 1; duration: 160 }
        NumberAnimation { target: picture; property: "scale"; from: 0.6; to: 1; duration: 340; easing.type: Easing.OutBack; easing.overshoot: 2 }
    }
}
