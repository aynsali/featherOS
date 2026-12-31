// Practice: the topic's cards, run by the rules service exactly as lessons always were (three hearts, up to three stars).
import QtQuick
import QtQuick.Layouts
import "."

ColumnLayout {
    id: q
    property var st
    property string lesson
    property var cards: []
    property int step: 0
    property int hearts: 3
    property string err
    property string outcome
    property string score
    property bool busy: false
    readonly property var card: cards[step] || ({})
    spacing: 12

    function start(id) {
        lesson = id; cards = []; step = 0; err = ""; outcome = ""; score = ""; busy = false; answer.text = ""
        Theme.act("lesson", {id: id}, function (l) {
            q.cards = l.cards; q.step = l.step; q.hearts = l.hearts
            if (q.card.type === "type") answer.take()
        })
    }
    function send(value) {
        if (busy) return
        busy = true
        Theme.act("answer", {id: lesson, step: step, value: value}, function (r) {
            q.busy = false
            if (r.failed) { q.outcome = "Out of hearts"; q.score = "Read it once more, then try again." }
            else if (!r.correct) { q.hearts = r.hearts; q.err = "Not quite. " + r.hearts + (r.hearts === 1 ? " heart left." : " hearts left.") }
            else if (r.finished) {
                q.outcome = r.stars === 3 ? "Flawless" : "Practice done"
                q.score = r.stars + " of 3 stars. " + (r.gained ? "+" + r.gained + " XP. " : "") + (Theme.coinWords(r.coins) ? Theme.coinWords(r.coins) + " coins are in your chest." : "")
            } else { q.step++; q.err = ""; answer.text = ""; if (q.card.type === "type") answer.take() }
        }, function () { q.busy = false })
    }

    Column {
        visible: q.outcome !== ""
        Layout.fillWidth: true
        spacing: 12
        StudyTitle { st: q.st; width: parent.width; text: q.outcome }
        Muted { width: parent.width; text: q.score }
        StudyButton { st: q.st; label: "Practise again"; onClicked: q.start(q.lesson) }
    }
    RowLayout {
        visible: q.outcome === "" && q.cards.length > 0
        Layout.fillWidth: true
        Muted { Layout.fillWidth: true; text: "Question " + (q.step + 1) + " of " + q.cards.length }
        Pips { shape: "heart"; count: q.hearts }
    }
    Bar { visible: q.outcome === ""; Layout.fillWidth: true; fill: q.st.accent; value: q.step / Math.max(1, q.cards.length) }
    Label { visible: q.outcome === "" && !!q.card.challenge; text: "Challenge question"; size: 13; font.weight: Font.DemiBold; color: q.st.accent }
    Label { visible: q.outcome === ""; Layout.fillWidth: true; text: q.card.text || q.card.q || ""; size: 16; font.weight: Font.DemiBold; wrapMode: Text.Wrap }
    CodeBlock { visible: q.outcome === "" && !!q.card.code; Layout.fillWidth: true; text: q.card.code || "" }
    StudyButton { st: q.st; visible: q.outcome === "" && q.card.type === "learn"; label: "Next"; onClicked: q.send("") }
    Repeater {
        model: q.outcome === "" && q.card.type === "choice" ? q.card.options : []
        Tap {
            Layout.fillWidth: true
            implicitHeight: Math.max(46, word.height + 20); ringRadius: 16
            onClicked: q.send(modelData)
            Rectangle { anchors.fill: parent; radius: 16; color: q.st.card; border.width: parent.hovered ? 2 : 0; border.color: q.st.accent }
            Label { id: word; x: 16; width: parent.width - 32; anchors.verticalCenter: parent.verticalCenter; text: modelData; wrapMode: Text.Wrap }
        }
    }
    RowLayout {
        visible: q.outcome === "" && q.card.type === "type"
        Layout.fillWidth: true
        spacing: 10
        Field { id: answer; Layout.fillWidth: true; hint: "Your answer"; onAccepted: q.send(text) }
        StudyButton { st: q.st; label: "Check"; onClicked: q.send(answer.text) }
    }
    Label { visible: q.outcome === ""; text: q.err; color: Theme.lesson; font.weight: Font.DemiBold }
}
