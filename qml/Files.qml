// Files, laid out like a tablet's: places on the left, big pictures on the right. Only the child's own folders
// and drives that are plugged in; what is deleted goes to the bin.
import QtQuick
import QtQuick.Layouts
import "."

RowLayout {
    id: files
    spacing: 18
    property var places: []
    property var rows: []
    property int more: 0
    property string place: ""       // the place chosen on the left
    property string path: ""        // the folder shown ("bin" for the bin)
    property string held: ""        // copied or cut, waiting to be pasted
    property bool cutting: false
    property var menu: null         // the item whose menu is open
    property var viewing: null      // the picture or text being looked at
    property string words: ""
    property string naming: ""      // "new" or the path being renamed
    property string note: ""
    readonly property bool inBin: path === "bin" || path.indexOf("/.local/share/Trash/files") >= 0
    readonly property bool deeper: path !== place

    function say(t) { note = t; if (t) hush.restart() }
    function loadPlaces() {
        var p = fb.places()
        if (JSON.stringify(p) !== JSON.stringify(places)) places = p
        if (!path && places.length) go(places[0].path, places[0].path)
    }
    function load() {
        var l = fb.list(path)
        if (l.missing && path !== place) { path = place; l = fb.list(path) }
        rows = l.rows || []
        more = l.more || 0
    }
    function go(where, root) {
        menu = null
        viewing = null
        if (root !== undefined) place = root
        path = where
        load()
        slide.go()
    }
    function up() { go(path.substring(0, path.lastIndexOf("/"))) }
    function open(item) {
        if (inBin) { menu = item; return }
        if (item.kind === "folder") return go(item.path)
        if (item.kind === "image" || item.kind === "text") {
            words = item.kind === "text" ? fb.readText(item.path) : ""
            viewing = item
            Theme.act("file_opened", {path: item.path}, function () {})
            return
        }
        say(fb.play(item.path, S.settings && S.settings.blocked ? S.settings.blocked : []))
    }
    function beside(step) {
        var pictures = rows.filter(function (r) { return r.kind === "image" })
        for (var i = 0; i < pictures.length; i++)
            if (viewing && pictures[i].path === viewing.path) return open(pictures[(i + step + pictures.length) % pictures.length])
    }
    function paste() {
        say(fb.paste(held, path, cutting))
        if (cutting) held = ""
    }
    function named(name) {
        say(naming === "new" ? fb.newFolder(path, name) : fb.rename(naming, name))
        naming = ""
    }
    function choose(what) {
        var item = menu
        menu = null
        if (what === "open") open(item)
        else if (what === "rename") { naming = item.path; namer.text = item.name; namer.take() }
        else if (what === "copy" || what === "move") { held = item.path; cutting = what === "move"; say("Open a folder, then press Paste.") }
        else if (what === "delete") say(fb.remove(item.path))
        else if (what === "restore") say(fb.restore(item.path))
    }
    function span(b) { return b >= 1073741824 ? (b / 1073741824).toFixed(1) + " GB" : b >= 1048576 ? (b / 1048576).toFixed(1) + " MB" : b >= 1024 ? Math.round(b / 1024) + " KB" : b + " B" }
    readonly property var looks: ({folder: ["folder", "#3ea6ff"], image: ["pic", "#af52de"], video: ["play", "#ff9500"], audio: ["music", "#ff2d55"], pdf: ["doc", "#ff453a"], text: ["doc", "#5856d6"], file: ["doc", "#8e8e93"]})

    Component.onCompleted: loadPlaces()
    Timer { interval: 4000; repeat: true; running: files.visible; onTriggered: { files.loadPlaces(); if (!files.menu && !files.viewing && !files.naming) files.load() } }
    Timer { id: hush; interval: 4500; onTriggered: files.note = "" }
    Connections {
        target: fb
        ignoreUnknownSignals: true
        function onChanged() { files.load() }
        function onFailed(message) { files.say(message) }
    }

    Column {
        Layout.preferredWidth: 184
        Layout.alignment: Qt.AlignTop
        spacing: 6
        Label { text: "Files"; size: 22; tight: -0.025; font.weight: Font.DemiBold; bottomPadding: 8 }
        Group {
            width: 184
            fill: Theme.s1
            Repeater {
                model: files.places
                Cell {
                    width: 184
                    icon: modelData.icon; tile: modelData.tile; title: modelData.name
                    selected: files.place === modelData.path; last: index === files.places.length - 1
                    onClicked: files.go(modelData.path, modelData.path)
                }
            }
        }
    }

    Item {
        Layout.fillWidth: true
        Layout.fillHeight: true
        ColumnLayout {
            anchors.fill: parent
            spacing: 10
            RowLayout {
                spacing: 8
                Cta { visible: files.deeper && !files.inBin; ghost: true; small: true; label: "‹ Back"; onClicked: files.up() }
                Label { Layout.fillWidth: true; text: files.inBin ? "Bin" : files.path.substring(files.path.lastIndexOf("/") + 1); size: 18; font.weight: Font.DemiBold; elide: Text.ElideRight }
                Cta { visible: !!files.held && !files.inBin; small: true; label: "Paste"; onClicked: files.paste() }
                Cta { visible: !files.inBin; ghost: true; small: true; label: "New folder"; onClicked: { files.naming = "new"; namer.text = ""; namer.take() } }
            }
            Muted { Layout.fillWidth: true; visible: !!files.note || files.inBin; text: files.note || "Deleted files stay here. Press one to put it back."; size: 13 }
            GridView {
                id: grid
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                reuseItems: true
                cacheBuffer: 200
                boundsBehavior: Flickable.StopAtBounds
                cellWidth: width / Math.max(1, Math.floor(width / 140))
                cellHeight: 152
                model: files.rows
                delegate: Tap {
                    id: tile
                    width: grid.cellWidth - 10
                    height: 144
                    ringRadius: 16
                    onClicked: files.open(modelData)
                    Rectangle { anchors.fill: parent; radius: 16; color: tile.hovered ? Theme.line : "transparent" }
                    Rectangle {
                        x: (parent.width - width) / 2; y: 8
                        width: 120; height: 90; radius: 12
                        color: modelData.thumb && picture.status === Image.Ready ? "transparent" : Theme.s1
                        Rectangle {
                            visible: picture.status !== Image.Ready
                            anchors.centerIn: parent
                            width: 52; height: 52; radius: 14
                            color: files.looks[modelData.kind][1]
                            Gl { anchors.centerIn: parent; size: 28; name: files.looks[modelData.kind][0]; color: "#ffffff" }
                        }
                        Image { id: picture; anchors.fill: parent; source: modelData.thumb; asynchronous: true; sourceSize: Qt.size(240, 180); opacity: status === Image.Ready ? 1 : 0; Behavior on opacity { NumberAnimation { duration: 180 } } }
                    }
                    Label { x: 6; y: 104; width: parent.width - 12; text: modelData.name; size: 13; horizontalAlignment: Text.AlignHCenter; elide: Text.ElideMiddle }
                    Muted { x: 6; y: 122; width: parent.width - 12; text: modelData.kind === "folder" ? "Folder" : files.span(modelData.size); size: 11; horizontalAlignment: Text.AlignHCenter }
                    Tap {
                        anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 4
                        width: 28; height: 28
                        onClicked: files.menu = modelData
                        Rectangle { anchors.fill: parent; radius: 14; color: Theme.s2; opacity: 0.92 }
                        Label { anchors.centerIn: parent; anchors.verticalCenterOffset: -4; text: "…"; size: 16; font.weight: Font.Bold }
                    }
                }
                Muted { anchors.centerIn: parent; visible: files.rows.length === 0; text: files.inBin ? "The bin is empty." : "Nothing here yet." }
                footer: Muted { visible: files.more > 0; text: files.more + " more are not shown. Sort them into folders."; size: 12 }
            }
        }
        Enter { id: slide; item: grid; rise: 14; from: 1; time: 300 }
    }

    // ---------- the menu for one item, and the box for a name ----------
    Rectangle {
        id: veil
        parent: files.parent
        anchors.fill: parent
        z: 20
        color: "#000000"
        readonly property bool open: !!files.menu || !!files.naming
        opacity: open ? 0.42 : 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: 180 } }
        MouseArea { anchors.fill: parent; onClicked: { files.menu = null; files.naming = "" } }
    }
    Rectangle {
        parent: files.parent
        z: 21
        anchors.centerIn: parent
        width: 280
        height: sheet.height + 24
        radius: 20
        color: Theme.s1
        border.color: Theme.line
        scale: files.menu ? 1 : 0.92
        opacity: files.menu ? 1 : 0
        visible: opacity > 0
        Behavior on scale { NumberAnimation { duration: 260; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
        Behavior on opacity { NumberAnimation { duration: 140 } }
        Column {
            id: sheet
            x: 12; y: 12
            width: parent.width - 24
            spacing: 8
            Label { width: parent.width; text: files.menu ? files.menu.name : ""; size: 14; font.weight: Font.DemiBold; elide: Text.ElideMiddle; horizontalAlignment: Text.AlignHCenter }
            Group {
                width: parent.width
                Repeater {
                    model: files.inBin ? [["restore", "Put it back", "restart", "#34a853"]]
                                       : [["open", "Open", "expand", "#0a84ff"], ["rename", "Rename", "doc", "#5856d6"], ["copy", "Copy", "grid", "#ff9500"], ["move", "Move", "send", "#af52de"], ["delete", "Delete", "trash", "#ff453a"]]
                    Cell { width: parent.width; icon: modelData[2]; tile: modelData[3]; title: modelData[1]; last: index === (files.inBin ? 0 : 4); onClicked: files.choose(modelData[0]) }
                }
            }
        }
    }
    Rectangle {
        parent: files.parent
        z: 21
        anchors.centerIn: parent
        width: 320
        height: 132
        radius: 20
        color: Theme.s1
        border.color: Theme.line
        opacity: files.naming ? 1 : 0
        scale: files.naming ? 1 : 0.92
        visible: opacity > 0
        Behavior on scale { NumberAnimation { duration: 260; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
        Behavior on opacity { NumberAnimation { duration: 140 } }
        Column {
            x: 16; y: 16
            width: parent.width - 32
            spacing: 12
            Field { id: namer; width: parent.width; hint: "Name"; onAccepted: files.named(text) }
            Row {
                anchors.right: parent.right
                spacing: 8
                Cta { ghost: true; small: true; label: "Cancel"; onClicked: files.naming = "" }
                Cta { small: true; label: files.naming === "new" ? "Make folder" : "Rename"; onClicked: files.named(namer.text) }
            }
        }
    }

    // ---------- looking at a picture or a text ----------
    Rectangle {
        parent: files.parent
        anchors.fill: parent
        z: 22
        radius: 14
        color: files.viewing && files.viewing.kind === "image" ? "#000000" : Theme.frame
        opacity: files.viewing ? 1 : 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: 180 } }
        MouseArea { anchors.fill: parent }
        Image {
            anchors.fill: parent; anchors.margins: 46
            source: files.viewing && files.viewing.kind === "image" ? files.viewing.url : ""
            sourceSize: Qt.size(1600, 1200)
            fillMode: Image.PreserveAspectFit
            asynchronous: true
            autoTransform: true
            cache: false
        }
        Scroll {
            visible: !!files.viewing && files.viewing.kind === "text"
            anchors.fill: parent; anchors.margins: 46
            Label { width: parent.width; text: files.words; textFormat: Text.PlainText; wrapMode: Text.WrapAnywhere; size: 14; font.family: "monospace" }
        }
        Row {
            anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 10
            spacing: 8
            Cta { visible: !!files.viewing && files.viewing.kind === "image"; ghost: true; small: true; label: "‹"; onClicked: files.beside(-1) }
            Cta { visible: !!files.viewing && files.viewing.kind === "image"; ghost: true; small: true; label: "›"; onClicked: files.beside(1) }
            Cta { small: true; label: "Done"; onClicked: files.viewing = null }
        }
    }
}
