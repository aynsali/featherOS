// The practice terminal: a real shell in a sandbox, one line at a time.
import QtQuick
import FeatherUI 1.0

Column {
    id: task
    property var card: ({})
    property string topic: ""
    property int step: 0
    property string log: ""
    property string cwd: "~"
    property bool ready: false
    property bool waiting: false
    property bool solved: false
    property bool hinted: false
    property var history: []
    property int back: 0
    function take() { input.forceActiveFocus() }
    function say(text) {
        var all = log + text
        if (all.length > 12000) all = all.slice(all.length - 12000)
        log = all
    }
    function start() {
        ready = false; waiting = true; solved = false; log = ""; cwd = "~"
        Theme.act("sys.term_open", {id: topic, step: step}, function (r) {
            task.waiting = false
            if (r.error) task.say(r.error + "\n")
            else { task.ready = true; task.cwd = r.cwd; task.take() }
        }, function () { task.waiting = false })
    }
    function enter() {
        var line = input.text
        if (!ready || waiting) return
        input.text = ""
        if (line.trim() === "") return say("$ \n")
        history = history.concat([line]); back = history.length
        say(cwd + " $ " + line + "\n")
        if (line.trim() === "clear") { log = ""; return }
        waiting = true
        Theme.act("sys.term_line", {id: topic, step: step, line: line}, function (r) {
            task.waiting = false
            if (r.out) task.say(r.out)
            if (r.cwd) task.cwd = r.cwd
            task.solved = !!r.solved
        }, function () { task.waiting = false })
    }
    Component.onCompleted: start()
    Component.onDestruction: Theme.act("sys.term_close", {}, function () {})
    spacing: 12

    Rectangle {
        width: parent.width; height: 300; radius: 18; color: "#05080b"
        border.width: 1; border.color: input.activeFocus ? Theme.accent : Theme.line
        MouseArea { anchors.fill: parent; onClicked: task.take() }
        Flickable {
            id: screen
            x: 14; y: 12; width: parent.width - 28; height: parent.height - 24
            clip: true; boundsBehavior: Flickable.StopAtBounds
            contentHeight: lines.height
            onContentHeightChanged: contentY = Math.max(0, contentHeight - height)
            Column {
                id: lines
                width: screen.width
                Text {
                    visible: task.log !== ""
                    width: parent.width; wrapMode: Text.WrapAnywhere; textFormat: Text.PlainText
                    text: task.log.replace(/\n$/, ""); color: "#dff5ea"; font.family: "Geist Mono"; font.pixelSize: 13
                }
                Row {
                    width: parent.width
                    spacing: 8
                    Text { id: prompt; text: task.ready ? task.cwd + " $" : task.waiting ? "Starting…" : ""; color: "#7fd8a8"; font.family: "Geist Mono"; font.pixelSize: 13 }
                    TextInput {
                        id: input
                        width: parent.width - prompt.width - 8
                        enabled: task.ready
                        color: "#ffffff"; font.family: "Geist Mono"; font.pixelSize: 13; clip: true
                        selectByMouse: true; activeFocusOnTab: true
                        Keys.onReturnPressed: task.enter()
                        Keys.onEnterPressed: task.enter()
                        Keys.onUpPressed: if (task.back > 0) text = task.history[--task.back]
                        Keys.onDownPressed: { task.back = Math.min(task.history.length, task.back + 1); text = task.history[task.back] || "" }
                    }
                }
            }
        }
    }
    Row {
        spacing: 10
        Cta { ghost: true; small: true; label: task.ready ? "Start again" : "Start"; enabled: !task.waiting; onClicked: task.start() }
        Cta { visible: !!task.card.hint && !task.hinted; ghost: true; small: true; label: "Hint"; onClicked: task.hinted = true }
        Muted { visible: task.solved; anchors.verticalCenter: parent.verticalCenter; color: Theme.accent; text: "That does it. Press Check." }
    }
    Muted { visible: task.hinted; width: parent.width; wrapMode: Text.Wrap; text: task.card.hint || "" }
}
