// An exam the parent wrote. The rules service keeps the clock and the answers; this only shows one question at a time.
import QtQuick
import QtQuick.Layouts
import "."

Item {
    id: ex
    property string examId
    property var sheet: null       // the question on screen, or the score
    property string picked
    property bool busy: false
    property real remaining: -1
    signal back()

    function start(id) { examId = id; sheet = null; send("exam_start", {id: id}) }
    function send(op, args) {
        busy = true
        Theme.act(op, args, function (r) {
            ex.busy = false
            var fresh = !ex.sheet || r.finished || ex.sheet.step !== r.step
            ex.sheet = r
            if (r.finished) { ex.remaining = -1; return }
            ex.remaining = r.left
            if (fresh) { ex.picked = ""; typed.text = ""; rise.go(); if (r.card.type === "type") typed.take() }
        }, function () { ex.busy = false; ex.back() })
    }
    function next() {
        var value = sheet.card.type === "choice" ? picked : typed.text
        if (busy || !value) return
        send("exam_answer", {id: examId, step: sheet.step, value: value})
    }
    Timer {
        interval: 1000; repeat: true
        running: ex.visible && ex.remaining >= 0 && ex.sheet !== null && !ex.sheet.finished
        onTriggered: { ex.remaining -= 1; if (ex.remaining <= 0 && !ex.busy) ex.send("exam_finish", {id: ex.examId}) }
    }

    // ---------- the score ----------
    Column {
        id: score
        visible: ex.sheet !== null && ex.sheet.finished === true
        anchors.centerIn: parent
        width: parent.width
        spacing: 14
        Emblem { size: 84; anchors.horizontalCenter: parent.horizontalCenter }
        Label { anchors.horizontalCenter: parent.horizontalCenter; text: score.visible ? ex.sheet.score + " of " + ex.sheet.total + " right" : ""; size: 38; tight: -0.035; font.weight: Font.DemiBold }
        Muted { width: parent.width; horizontalAlignment: Text.AlignHCenter; text: score.visible ? ex.sheet.title + " · " + Theme.span(ex.sheet.seconds) + (ex.sheet.gained ? " · +" + ex.sheet.gained + " XP" : "") + (Theme.coinWords(ex.sheet.coins) ? " · " + Theme.coinWords(ex.sheet.coins) + " coins in your chest" : "") : "" }
        Cta { anchors.horizontalCenter: parent.horizontalCenter; label: "Back"; onClicked: ex.back() }
    }

    // ---------- one question ----------
    ColumnLayout {
        id: paper
        visible: ex.sheet !== null && ex.sheet.finished === false
        anchors.fill: parent
        spacing: 14
        RowLayout {
            spacing: 12
            Cta { ghost: true; small: true; label: "Leave"; onClicked: ex.back() }
            Label { Layout.fillWidth: true; text: paper.visible ? ex.sheet.title : ""; size: 22; tight: -0.025; font.weight: Font.DemiBold; elide: Text.ElideRight }
            Muted { visible: ex.remaining >= 0; text: Math.floor(Math.max(0, ex.remaining) / 60) + ":" + ("0" + Math.floor(Math.max(0, ex.remaining) % 60)).slice(-2) + " left"; wrapMode: Text.NoWrap; color: ex.remaining < 60 ? Theme.lesson : Theme.text2 }
            Muted { text: paper.visible ? (ex.sheet.step + 1) + " of " + ex.sheet.total : ""; wrapMode: Text.NoWrap }
        }
        Bar { Layout.fillWidth: true; value: paper.visible ? ex.sheet.step / Math.max(1, ex.sheet.total) : 0 }
        Scroll {
            id: body
            Layout.fillWidth: true
            Layout.fillHeight: true
            Label { width: parent.width; text: paper.visible ? ex.sheet.card.q : ""; size: 18; font.weight: Font.DemiBold; wrapMode: Text.Wrap }
            Repeater {
                model: paper.visible && ex.sheet.card.type === "choice" ? ex.sheet.card.options : []
                Tap {
                    width: parent.width; height: Math.max(48, word.height + 22); ringRadius: 18
                    onClicked: ex.picked = modelData
                    Rectangle { anchors.fill: parent; radius: 18; color: ex.picked === modelData ? Theme.accent : Theme.s1; border.color: parent.hovered ? Theme.accent : Theme.line }
                    Label { id: word; x: 16; width: parent.width - 32; anchors.verticalCenter: parent.verticalCenter; text: modelData; wrapMode: Text.Wrap; color: ex.picked === modelData ? Theme.accentText : Theme.text }
                }
            }
            Field { id: typed; visible: paper.visible && ex.sheet.card.type === "type"; width: parent.width; hint: "Your answer"; onAccepted: ex.next() }
            Cta { label: paper.visible && ex.sheet.step + 1 === ex.sheet.total ? "Hand in" : "Next"; enabled: !ex.busy && (paper.visible && ex.sheet.card.type === "choice" ? ex.picked !== "" : typed.text !== ""); onClicked: ex.next() }
            Muted { width: parent.width; text: "The score comes at the end. The clock keeps running if you leave."; visible: ex.remaining >= 0 }
        }
    }
    Enter { id: rise; item: body; rise: 16; from: 1; time: 420 }
}
