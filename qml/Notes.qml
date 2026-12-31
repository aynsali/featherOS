import QtQuick
import QtQuick.Layouts
import "."

ColumnLayout {
    id: notes
    spacing: 14
    property var list: []
    property string current
    function refresh() { Theme.act("sys.notes", {}, function (l) { notes.list = l }) }
    Component.onCompleted: refresh()
    RowLayout {
        Label { Layout.fillWidth: true; text: "Notes"; size: 22; tight: -0.025; font.weight: Font.DemiBold }
        Cta { ghost: true; small: true; label: "New note"; onClicked: { notes.current = ""; name.text = ""; body.text = ""; name.take() } }
    }
    RowLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: 12
        Scroll {
            Layout.preferredWidth: 200
            Layout.fillHeight: true
            Repeater {
                model: notes.list
                ListItem {
                    width: parent.width
                    title: modelData
                    on: notes.current === modelData
                    onClicked: {
                        var n = modelData
                        Theme.act("sys.note_read", {name: n}, function (t) { notes.current = n; name.text = n; body.text = t })
                    }
                }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 10
            Field { id: name; Layout.fillWidth: true; hint: "Name of the note" }
            Editor { id: body; mono: false; Layout.fillWidth: true; Layout.fillHeight: true }
            Cta { label: "Save"; onClicked: Theme.act("sys.note_save", {name: name.text, text: body.text}, function (n) { notes.current = n; name.text = n; sh.note("Saved"); notes.refresh() }) }
        }
    }
}
