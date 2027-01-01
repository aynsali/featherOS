// The Python studio: your programs on the left, the program in the middle, what it says below.
// Programs are files in the FeatherCode folder and are saved as you type.
import QtQuick
import "."

Item {
    id: code
    property var files: []
    property string current: ""
    property bool dirty: false
    property bool running: false
    property string out: ""
    readonly property string starter: 'name = "Feather"\nprint("Hello from", name)\n'
    readonly property bool asks: /\binput\(/.test(src.text)

    function refresh(then) { Theme.act("sys.file_pys", {}, function (l) { code.files = l; if (then) then(l) }) }
    function open(name) {
        save()
        Theme.act("sys.file_py_read", {name: name}, function (t) { code.current = name; src.text = t; code.dirty = false; code.out = ""; src.take() })
    }
    function free(base) { var n = base, i = 2; while (files.indexOf(n) >= 0) n = base + " " + i++; return n }
    function fresh() {
        save()
        current = free("program"); src.text = starter; dirty = true; out = ""
        save(); src.take()
    }
    function save() {
        later.stop()
        if (!dirty || current === "") return
        dirty = false
        Theme.act("sys.file_py_save", {name: current, text: src.text}, function () { code.refresh() })
    }
    function run() {
        if (running) return
        if (asks && given.text === "") { out = "Your program asks a question. Type the answer in the box above, then press Run."; given.take(); return }
        save()
        running = true
        Theme.act("sys.run", {code: src.text, stdin: given.text ? given.text + "\n" : ""}, function (r) {
            code.running = false
            code.out = r.out || "(the program said nothing)"
            if (r.gained) sh.note("First working program today: +" + r.gained + " XP")
        }, function () { code.running = false })
    }
    Component.onCompleted: refresh(function (l) { if (l.length) code.open(l[0]); else code.fresh() })
    Component.onDestruction: save()
    Timer { id: later; interval: 900; onTriggered: code.save() }
    Shortcut { sequences: ["Ctrl+Return", "Ctrl+Enter"]; onActivated: code.run() }

    // ---------- your programs ----------
    Item {
        id: side
        x: 12; y: 10; width: 188; height: parent.height - 22
        Cta { id: add; width: parent.width; ghost: true; label: "New program"; onClicked: code.fresh() }
        Scroll {
            y: add.height + 12; width: parent.width; height: parent.height - y
            spacing: 4
            Repeater {
                model: code.files
                ListItem { width: parent.width; title: modelData; on: code.current === modelData; onClicked: code.open(modelData) }
            }
        }
    }

    // ---------- the program ----------
    Item {
        x: side.x + side.width + 12; y: 10; width: parent.width - x - 12; height: parent.height - 22
        Row {
            id: head
            width: parent.width; spacing: 10; height: 44
            Label { width: parent.width - go.width - 10; anchors.verticalCenter: parent.verticalCenter; text: code.current + ".py"; size: 17; font.weight: Font.DemiBold; elide: Text.ElideRight }
            GameButton { id: go; anchors.verticalCenter: parent.verticalCenter; icon: "play"; label: code.running ? "Running…" : "Run"; enabled: !code.running; onClicked: code.run() }
        }
        Editor {
            id: src
            y: head.height + 10; width: parent.width
            height: parent.height - y - foot.height - 10
            onTyped: { code.dirty = true; later.restart() }
        }
        Column {
            id: foot
            anchors.bottom: parent.bottom; width: parent.width; spacing: 6
            Muted { visible: code.asks; width: parent.width; size: 12; text: "Your program asks questions. Type the answers here, one on each line, then press Run." }
            Editor { id: given; visible: code.asks; width: parent.width; height: 58 }
            Muted { size: 12; text: "Output" }
            Rectangle {
                width: parent.width; height: 132; radius: 18; color: "#05080b"; border.width: 1; border.color: Theme.line
                Flickable {
                    anchors.fill: parent; anchors.margins: 14; clip: true
                    contentHeight: said.height; boundsBehavior: Flickable.StopAtBounds
                    Text {
                        id: said
                        width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText
                        text: code.running ? "Running…" : code.out || "Press Run, or Ctrl and Enter, to see what your program says."
                        color: code.out ? "#dff5ea" : "#7d8a96"; font.family: "Geist Mono"; font.pixelSize: 13
                    }
                }
            }
        }
    }
}
