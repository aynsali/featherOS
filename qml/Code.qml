import QtQuick
import QtQuick.Layouts
import "."

ColumnLayout {
    id: code
    spacing: 14
    property string out
    property bool running: false
    function run() {
        running = true
        Theme.act("sys.run", {code: src.text}, function (r) {
            code.running = false
            code.out = r.out || "(no output)"
            if (r.gained) sh.note("First working program today: +" + r.gained + " XP")
        }, function () { code.running = false })
    }
    Component.onCompleted: src.take()
    RowLayout {
        Label { Layout.fillWidth: true; text: "Python studio"; size: 22; tight: -0.025; font.weight: Font.DemiBold }
        Cta { label: "Run"; enabled: !code.running; onClicked: code.run() }
    }
    Editor { id: src; Layout.fillWidth: true; Layout.fillHeight: true; text: 'name = "Feather"\nprint("Hello from", name)' }
    Editor { Layout.fillWidth: true; Layout.preferredHeight: 150; text: code.running ? "Running…" : code.out; enabled: false }
}
