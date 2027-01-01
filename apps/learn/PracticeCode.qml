// Write a program: Run shows what it does and costs nothing, Check tries it against the tests.
import QtQuick
import FeatherUI 1.0

Column {
    id: task
    property var card: ({})
    property string topic: ""
    property int step: 0
    property var fail: null           // the first test that did not pass
    property string out: ""
    property bool running: false
    property bool hinted: false
    readonly property string code: editor.text
    readonly property var example: card.tests && card.tests.length ? card.tests[0] : ({})
    readonly property bool bash: card.lang === "bash"
    readonly property bool asks: example["in"] !== undefined || /\binput\(|\bread\b/.test(editor.text)
    readonly property bool changed: editor.text.trim() !== "" && editor.text !== (card.start || "")
    function take() { editor.take() }
    // values with spaces are quoted, as they would be typed
    function line(args) { return args.map(function (a) { a = String(a); return a === "" || /[^A-Za-z0-9_.\/=-]/.test(a) ? "'" + a.replace(/'/g, "'\\''") + "'" : a }).join(" ") }
    readonly property bool told: !!fail || out !== ""   // a result is showing, so the editor gives it room
    function run() {
        if (running) return
        running = true
        Theme.act("sys.code_run", {id: topic, step: step, code: editor.text, stdin: given.text ? given.text + "\n" : ""},
            function (r) { task.running = false; task.fail = null; task.out = r.out || "(no output)" },
            function () { task.running = false })
    }
    spacing: 12

    Muted {
        visible: text !== ""; width: parent.width; wrapMode: Text.Wrap
        text: [(task.card.need || []).length ? "Use " + task.card.need.join(", ") : "", (task.card.ban || []).length ? "Do it without " + task.card.ban.join(", ") : ""].filter(Boolean).join(". ")
    }
    Muted {
        visible: task.example.run !== undefined; width: parent.width; wrapMode: Text.Wrap
        text: visible ? "Example: " + task.example.run + " gives " + task.example.want : ""
    }
    Muted {
        visible: !!task.example.args; width: parent.width; wrapMode: Text.Wrap
        text: visible ? "Run with: " + task.line(task.example.args) : ""
    }
    Muted { visible: task.example.out !== undefined; text: "It should print" }
    CodeBlock { visible: task.example.out !== undefined; width: parent.width; text: visible ? String(task.example.out) : "" }

    Editor { id: editor; width: parent.width; height: task.told ? 112 : 180; text: task.card.start || "" }

    Muted { visible: task.asks; text: "What your program is given when you press Run, one line for each answer" }
    Editor { id: given; visible: task.asks; width: parent.width; height: 72; text: task.example["in"] !== undefined ? String(task.example["in"]).replace(/\n$/, "") : "" }

    Row {
        spacing: 10
        Cta { ghost: true; small: true; label: task.running ? "Running…" : "Run"; enabled: !task.running; onClicked: task.run() }
        Cta { visible: !!task.card.hint && !task.hinted; ghost: true; small: true; label: "Hint"; onClicked: task.hinted = true }
    }
    Muted { visible: task.hinted; width: parent.width; wrapMode: Text.Wrap; text: task.card.hint || "" }

    Rectangle {
        visible: !!task.fail
        width: parent.width; height: wrong.height + 28; radius: 16; color: Theme.s2; border.width: 1; border.color: Theme.lesson
        Text {
            id: wrong
            x: 16; y: 14; width: parent.width - 32; wrapMode: Text.Wrap; textFormat: Text.PlainText
            color: Theme.text; font.family: "Geist Mono"; font.pixelSize: 13
            text: !task.fail ? "" : "Test " + task.fail.n + (task.fail.call !== undefined ? ": " + String(task.fail.call).replace(/\n$/, "") : "")
                + (task.fail.args ? "\nRun with: " + task.line(task.fail.args) : "")
                + "\nYour program gave: " + (task.fail.got === "" ? "nothing" : task.fail.got)
                + (task.fail.want !== "" ? "\nExpected: " + task.fail.want : "")
        }
    }
    Muted { visible: task.out !== ""; text: "Output" }
    CodeBlock { visible: task.out !== ""; width: parent.width; text: task.out }
}
