// Notes: cards with colours, pinned ones first, checklists, and saving by itself as you type.
import QtQuick
import "."

Item {
    id: notes
    property var list: []
    property bool open: false
    property string old: ""            // the name the open note is saved under
    property string colour: ""
    property bool pinned: false
    property bool checklist: false
    property var items: []             // [{on, text}] while the open note is a checklist
    property bool dirty: false
    readonly property var shades: ({"": [Theme.s2, Theme.s2], red: ["#5c2b29", "#faafa8"], amber: ["#55430c", "#fff3a6"], green: ["#264d3b", "#dcf2d0"],
                                    teal: ["#0c5a55", "#b4ddd3"], blue: ["#284255", "#c3d9f7"]})
    function shade(c) { return (shades[c] || shades[""])[Theme.light ? 1 : 0] }
    readonly property var shown: {
        var q = find.text.trim().toLowerCase()
        return q === "" ? list : list.filter(function (n) { return (n.name + "\n" + n.text).toLowerCase().indexOf(q) >= 0 })
    }
    function refresh() { Theme.act("sys.notes", {}, function (l) { notes.list = l }) }
    Component.onCompleted: refresh()
    Component.onDestruction: save()

    // a checklist is a text in which every line starts with [ ] or [x]
    function parse(text) {
        var lines = text.split("\n").filter(function (l) { return l !== "" })
        if (!lines.length || !lines.every(function (l) { return /^\[[ x]\] /.test(l) })) return null
        return lines.map(function (l) { return {on: l.charAt(1) === "x", text: l.slice(4)} })
    }
    function text() {
        if (!checklist) return body.text
        return items.map(function (i) { return (i.on ? "[x] " : "[ ] ") + i.text }).join("\n")
    }
    function edit(n) {
        old = n ? n.name : ""; colour = n ? n.colour : ""; pinned = n ? n.pinned : false
        var l = n ? parse(n.text) : null
        checklist = !!l; items = l || []
        title.text = old; body.text = n && !l ? n.text : ""
        open = true; dirty = false
        if (!n) title.take()
    }
    function changed() { if (open) { dirty = true; later.restart() } }
    function save() {
        later.stop()
        if (!open || !dirty) return
        var content = text()
        if (title.text.trim() === "" && content.trim() === "") return
        dirty = false
        Theme.act("sys.note_save", {name: title.text, old: old, text: content, colour: colour, pinned: pinned}, function (n) {
            notes.old = n
            notes.refresh()
        })
    }
    function back() { save(); open = false; refresh() }
    function toggleList() {
        if (checklist) { var t = items.map(function (i) { return i.text }).join("\n"); checklist = false; body.text = t }
        else { items = body.text.split("\n").filter(function (l) { return l.trim() !== "" }).map(function (l) { return {on: false, text: l} }); checklist = true }
        changed()
    }
    function setItems(list) { items = list; changed() }
    function add(text) { if (text.trim() !== "") setItems(items.concat([{on: false, text: text.trim()}])) }
    Timer { id: later; interval: 900; onTriggered: notes.save() }

    // ---------- all notes ----------
    Item {
        visible: !notes.open
        anchors.fill: parent
        anchors.margins: 14
        Row {
            id: tools
            spacing: 10
            Field { id: find; width: Math.max(220, Math.min(420, notes.width - 358)); icon: "search"; hint: "Search your notes" }
            Cta { ghost: true; label: "New list"; onClicked: { notes.edit(null); notes.checklist = true } }
            Cta { label: "New note"; onClicked: notes.edit(null) }
        }
        Muted {
            visible: notes.shown.length === 0
            anchors.centerIn: parent
            text: notes.list.length ? "No note has that in it." : "Your notes will show here. Start one with New note."
        }
        Scroll {
            id: wall
            y: tools.height + 16; width: parent.width; height: parent.height - y
            Flow {
                id: flow
                width: parent.width
                spacing: 12
                readonly property int across: Math.max(1, Math.floor((width + 12) / 232))
                Repeater {
                    model: notes.shown
                    Tap {
                        width: Math.floor((flow.width - (flow.across - 1) * 12) / flow.across); height: card.height; ringRadius: 20
                        Accessible.name: modelData.name
                        onClicked: notes.edit(modelData)
                        readonly property var checks: notes.parse(modelData.text)
                        Rectangle {
                            id: card
                            width: parent.width; height: inside.height + 32; radius: 20
                            color: notes.shade(modelData.colour)
                            border.width: parent.hovered ? 2 : 1; border.color: parent.hovered ? Theme.accent : Theme.line
                            Column {
                                id: inside
                                x: 16; y: 16; width: parent.width - 32; spacing: 6
                                Row {
                                    width: parent.width; spacing: 6
                                    Label { width: parent.width - (modelData.pinned ? 24 : 0); text: modelData.name; size: 15; font.weight: Font.DemiBold; elide: Text.ElideRight }
                                    Gl { visible: modelData.pinned; size: 18; name: "pin-fill"; color: Theme.text }
                                }
                                Label {
                                    visible: !parent.parent.parent.checks && modelData.text !== ""
                                    width: parent.width; text: modelData.text; wrapMode: Text.Wrap; maximumLineCount: 7; elide: Text.ElideRight; size: 13; lineHeight: 1.25
                                }
                                Repeater {
                                    model: card.parent.checks ? card.parent.checks.slice(0, 6) : []
                                    Label {
                                        width: inside.width; elide: Text.ElideRight; size: 13; opacity: modelData.on ? 0.55 : 1
                                        font.strikeout: modelData.on; text: (modelData.on ? "☑  " : "☐  ") + modelData.text
                                    }
                                }
                                Muted { visible: !!card.parent.checks && card.parent.checks.length > 6; size: 12; text: card.parent.checks ? (card.parent.checks.length - 6) + " more" : "" }
                            }
                        }
                    }
                }
            }
        }
    }

    // ---------- one note ----------
    Rectangle {
        visible: notes.open
        anchors.fill: parent
        anchors.margins: 10
        radius: 22
        color: notes.shade(notes.colour)
        border.width: 1; border.color: Theme.line
        MouseArea { anchors.fill: parent }
        Row {
            id: bar
            x: 12; y: 10; spacing: 6
            IconBtn { icon: "back"; name: "Back to all notes"; onClicked: notes.back() }
            Field { id: title; width: Math.max(160, notes.width - 44 - 40 * 4 - 6 * 28 - 70); color: "transparent"; hint: "Title"; input.font.pixelSize: 19; input.onTextEdited: notes.changed() }
            Repeater {
                model: ["", "red", "amber", "green", "teal", "blue"]
                Tap {
                    width: 28; height: 40; ringRadius: 14
                    Accessible.name: modelData === "" ? "No colour" : modelData + " note"
                    onClicked: { notes.colour = modelData; notes.changed() }
                    Rectangle {
                        anchors.centerIn: parent; width: 22; height: 22; radius: 11
                        color: notes.shade(modelData); border.width: notes.colour === modelData ? 3 : 1; border.color: notes.colour === modelData ? Theme.text : Theme.line2
                    }
                }
            }
            IconBtn { icon: notes.pinned ? "pin-fill" : "pin"; name: notes.pinned ? "Unpin" : "Pin to the top"; onClicked: { notes.pinned = !notes.pinned; notes.changed() } }
            IconBtn { icon: "checklist"; name: notes.checklist ? "Turn into text" : "Turn into a checklist"; on: notes.checklist; onClicked: notes.toggleList() }
            IconBtn {
                icon: "trash"; name: "Move to the bin"
                onClicked: {
                    later.stop(); notes.dirty = false
                    if (notes.old === "") { notes.open = false; return }
                    Theme.act("sys.note_delete", {name: notes.old}, function () { notes.open = false; sh.note("Moved to the bin in Files"); notes.refresh() })
                }
            }
        }
        Editor {
            id: body
            visible: !notes.checklist
            mono: false
            color: "transparent"; border.color: "transparent"
            x: 12; y: bar.y + bar.height + 8; width: parent.width - 24; height: parent.height - y - 12
            onTyped: notes.changed()
        }
        Scroll {
            visible: notes.checklist
            x: 24; y: bar.y + bar.height + 12; width: parent.width - 48; height: parent.height - y - 12
            spacing: 4
            Repeater {
                model: notes.items
                Row {
                    width: parent.width; spacing: 10
                    Tap {
                        width: 30; height: 36; ringRadius: 10
                        Accessible.name: modelData.on ? "Not done" : "Done"
                        onClicked: { var l = notes.items.slice(); l[index] = {on: !modelData.on, text: line.text}; notes.setItems(l) }
                        Rectangle {
                            anchors.centerIn: parent; width: 22; height: 22; radius: 7
                            color: modelData.on ? Theme.accent : "transparent"; border.width: modelData.on ? 0 : 2; border.color: Theme.text2
                            Gl { visible: modelData.on; anchors.centerIn: parent; size: 14; name: "check"; color: Theme.accentText }
                        }
                    }
                    TextInput {
                        id: line
                        width: parent.width - 100; height: 36; verticalAlignment: TextInput.AlignVCenter; clip: true; selectByMouse: true
                        text: modelData.text; color: Theme.text; opacity: modelData.on ? 0.55 : 1
                        font.family: "Roboto"; font.pixelSize: 15; font.strikeout: modelData.on
                        // kept without redrawing the list, so the cursor stays where it is
                        onTextEdited: { notes.items[index].text = text; notes.changed() }
                    }
                    IconBtn { size: 36; icon: "close"; name: "Remove this line"; onClicked: { var l = notes.items.slice(); l.splice(index, 1); notes.setItems(l) } }
                }
            }
            Field { id: more; width: parent.width; icon: "plus"; hint: "Add an item, then press Enter"; onAccepted: { notes.add(text); text = ""; take() } }
        }
    }
}
