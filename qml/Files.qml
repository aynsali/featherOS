// Files: places down the side, the folder on its panel, a path bar underneath. Only the child's own folders;
// USB drives are looked at here and copied in, and what is deleted goes to the bin.
import QtQuick
import "."

Item {
    id: files
    property var places: []
    property var rows: []
    property int more: 0
    property string place: ""
    property string path: ""        // the folder shown; "bin", or "usb:NAME/folder" for a drive
    property var clip: []           // copied or cut, waiting to be pasted
    property bool cutting: false
    property var sel: ({})          // chosen paths
    property int cursor: -1         // where the keyboard is
    property var viewing: null
    property string words: ""
    property string naming: ""      // "folder", "file" or the path being renamed
    property string note: ""
    property bool listed: false     // list or grid
    property string sort: "name"
    readonly property bool usb: path.indexOf("usb:") === 0
    readonly property bool inBin: path === "bin" || path.indexOf("/.local/share/Trash/files") >= 0
    readonly property bool deeper: path !== place
    readonly property var chosen: rows.filter(function (r) { return !!sel[r.path] })

    function say(t) { note = t; if (t) hush.restart() }
    function loadPlaces() {
        var p = fb.places()
        if (JSON.stringify(p) !== JSON.stringify(places)) places = p
        if (!path && places.length) go(home(), home())
    }
    function home() { for (var i = 0; i < places.length; i++) if (places[i].icon === "home") return places[i].path; return places.length ? places[0].path : "" }
    function kindByName(n) {
        var e = n.split(".").pop().toLowerCase()
        var map = {jpg: "image", jpeg: "image", png: "image", gif: "image", webp: "image", mp4: "video", mkv: "video", webm: "video", mp3: "audio", ogg: "audio", wav: "audio", m4a: "audio", pdf: "pdf", doc: "doc", docx: "doc", odt: "doc", xls: "sheet", xlsx: "sheet", ods: "sheet", ppt: "slides", pptx: "slides", zip: "archive", txt: "text", py: "code"}
        return map[e] || "file"
    }
    function load() {
        if (usb) {
            var want = path
            Theme.act("usb_list", {path: path.slice(4)}, function (d) {
                if (files.path !== want) return
                files.put(d.rows.map(function (r) { return {name: r.name, path: want + "/" + r.name, kind: r.dir ? "folder" : files.kindByName(r.name), size: r.size, thumb: "", locked: false} }), 0)
            }, function () { files.go(files.home(), files.home()) })
            return
        }
        if (search.text.trim()) return put(fb.search(path === "bin" ? "" : path, search.text, sort), 0)
        var l = fb.list(path, sort)
        if (l.missing && path !== place) { path = place; l = fb.list(path, sort) }
        put(l.rows || [], l.more || 0)
    }
    function put(list, extra) {
        more = extra
        if (JSON.stringify(list) === JSON.stringify(rows)) return
        var keep = view.contentY
        rows = list
        view.contentY = Math.max(0, Math.min(keep, view.contentHeight - view.height))
    }
    function go(where, root) {
        menu.hide(); viewing = null; sel = ({}); cursor = -1
        if (root !== undefined) place = root
        search.text = ""
        path = where
        rows = []
        load()
        view.contentY = 0
        slide.go()
    }
    function up() { if (deeper) go(path.substring(0, path.lastIndexOf("/"))) }
    function open(item) {
        if (item.kind === "folder") return go(item.path)
        if (usb) return take(item)
        if (inBin) return say("Right click it and choose Restore first.")
        if (item.locked) return say("\"" + item.name + "\" is waiting for your parent. They can allow it on their dashboard.")
        if (item.kind === "image" || item.kind === "text" || item.kind === "code") {
            words = item.kind === "image" ? "" : fb.readText(item.path)
            viewing = item
            Theme.act("file_opened", {path: item.path}, function () {})
            return
        }
        if (item.kind === "audio") return Theme.apps.audio ? sh.open("audio", item.path) : say("Sound files play in the Audio app.")
        say(fb.play(item.path, S.settings && S.settings.blocked ? S.settings.blocked : []))
    }
    function take(item) {
        say("Copying " + item.name + "…")
        Theme.act("usb_take", {path: item.path.slice(4)}, function () { files.say(item.name + " is in Downloads. It opens after your parent allows it.") }, function (why) { files.say(why) })
    }
    function beside(step) {
        var pictures = rows.filter(function (r) { return r.kind === "image" && !r.locked })
        for (var i = 0; i < pictures.length; i++)
            if (viewing && pictures[i].path === viewing.path) return open(pictures[(i + step + pictures.length) % pictures.length])
    }
    function pick(index, mods) {
        var s = {}
        if (mods & Qt.ShiftModifier && cursor >= 0) {
            for (var i = Math.min(cursor, index); i <= Math.max(cursor, index); i++) s[rows[i].path] = true
        } else {
            if (mods & Qt.ControlModifier) for (var k in sel) s[k] = true
            if (mods & Qt.ControlModifier && s[rows[index].path]) delete s[rows[index].path]
            else s[rows[index].path] = true
            cursor = index
        }
        sel = s
        keys.forceActiveFocus()
    }
    function all() { var s = {}; rows.forEach(function (r) { s[r.path] = true }); sel = s }
    function copy(cut) {
        if (!chosen.length || usb) return
        clip = chosen.map(function (r) { return r.path }); cutting = cut
        say((cut ? "Cut " : "Copied ") + clip.length + (clip.length === 1 ? " item." : " items.") + " Open a folder and paste.")
    }
    function paste(into) {
        var where = into || path, wrong = ""
        if (usb || inBin) return
        clip.forEach(function (p) { wrong = fb.paste(p, where, cutting) || wrong })
        if (cutting) clip = []
        say(wrong)
    }
    function bin() {
        if (usb) return
        var wrong = ""
        chosen.forEach(function (r) { wrong = (inBin ? "" : fb.remove(r.path)) || wrong })
        sel = ({})
        say(wrong)
    }
    function rename() {
        if (chosen.length !== 1 || usb || inBin) return
        naming = chosen[0].path; namer.text = chosen[0].name; namer.take()
    }
    function named(name) {
        say(naming === "folder" ? fb.newFolder(path, name) : naming === "file" ? fb.newFile(path, name) : fb.rename(naming, name))
        naming = ""
        keys.forceActiveFocus()
    }
    function span(b) { return b >= 1073741824 ? (b / 1073741824).toFixed(1) + " GB" : b >= 1048576 ? (b / 1048576).toFixed(1) + " MB" : b >= 1024 ? Math.round(b / 1024) + " KB" : b + " B" }
    function kindWord(r) { return r.locked ? "Waiting for your parent" : ({folder: "Folder", image: "Picture", video: "Video", audio: "Sound", pdf: "PDF", text: "Text", code: "Code", doc: "Document", sheet: "Spreadsheet", slides: "Slides", archive: "Archive", file: "File"})[r.kind] }
    function art(r) { return Theme.img("ftype", r.kind, Theme.hex(Theme.accent)) }
    function context(x, y, item) {
        var list
        if (item && usb) list = [{id: "open", icon: item.kind === "folder" ? "folder" : "download", label: item.kind === "folder" ? "Open" : "Copy to Downloads"}]
        else if (item && inBin) list = [{id: "restore", icon: "restore_bin", label: "Restore"}]
        else if (item) list = [{id: "open", icon: "forward", label: "Open", off: item.locked || chosen.length > 1}, {id: "-"},
            {id: "cut", icon: "cut", label: "Cut"}, {id: "copy", icon: "copy", label: "Copy", off: item.locked}, {id: "paste", icon: "paste", label: "Paste into folder", off: !clip.length || item.kind !== "folder"}, {id: "-"},
            {id: "rename", icon: "pencil", label: "Rename", off: chosen.length > 1}, {id: "delete", icon: "trash", label: "Move to bin"}]
        else list = [{id: "folder", icon: "folder", label: "New folder", off: usb || inBin}, {id: "file", icon: "doc", label: "New text file", off: usb || inBin},
            {id: "paste", icon: "paste", label: "Paste", off: !clip.length || usb || inBin}, {id: "all", icon: "checklist", label: "Select all"}, {id: "-"},
            {id: "sort:name", label: "Sort by name", tick: sort === "name"}, {id: "sort:date", label: "Sort by date", tick: sort === "date"},
            {id: "sort:size", label: "Sort by size", tick: sort === "size"}, {id: "sort:type", label: "Sort by type", tick: sort === "type"}]
        menu.show(x, y, list)
    }
    function act(what) {
        var one = chosen[0]
        if (what === "open" && one) open(one)
        else if (what === "restore") { chosen.forEach(function (r) { say(fb.restore(r.path)) }); sel = ({}) }
        else if (what === "cut" || what === "copy") copy(what === "cut")
        else if (what === "paste") paste(one && one.kind === "folder" ? one.path : "")
        else if (what === "rename") rename()
        else if (what === "delete") bin()
        else if (what === "folder" || what === "file") { naming = what; namer.text = what === "folder" ? "New folder" : "Note.txt"; namer.take() }
        else if (what === "all") all()
        else if (what.indexOf("sort:") === 0) { sort = what.slice(5); load() }
    }
    // dragging the chosen items onto a folder or a place moves them there
    property bool dragging: false
    function dropAt(x, y) {
        var p = files.mapToItem(view.contentItem, x, y), i = view.indexAt(p.x, p.y)
        var target = i >= 0 && rows[i].kind === "folder" && !sel[rows[i].path] ? rows[i].path : ""
        if (!target) for (var k = 0; k < rail.count; k++) {
            var it = rail.itemAt(k), q = files.mapToItem(it, x, y)
            if (it.contains(q) && places[k].path !== "bin" && places[k].path.indexOf("usb:") !== 0 && places[k].path !== path) target = places[k].path
            else if (it.contains(q) && places[k].path === "bin") { bin(); return }
        }
        if (!target || usb || inBin) return
        var wrong = ""
        chosen.forEach(function (r) { wrong = fb.paste(r.path, target, true) || wrong })
        sel = ({})
        say(wrong)
    }

    function openArg(a) {   // a place by name, such as Downloads
        for (var i = 0; i < places.length; i++) if (places[i].name === a) return go(places[i].path, places[i].path)
    }
    Component.onCompleted: { loadPlaces(); keys.forceActiveFocus() }
    Timer { interval: 4000; repeat: true; running: files.visible; onTriggered: { files.loadPlaces(); if (!menu.visible && !files.viewing && !files.naming && !files.dragging) files.load() } }
    Timer { id: hush; interval: 4500; onTriggered: files.note = "" }
    Connections {
        target: fb
        ignoreUnknownSignals: true
        function onChanged() { files.load() }
        function onFailed(message) { files.say(message) }
    }
    FocusScope {
        id: keys
        focus: true
        Keys.onPressed: function (e) {
            var ctrl = e.modifiers & Qt.ControlModifier, cols = files.listed ? 1 : view.cols
            e.accepted = true
            if (files.viewing) {
                if (e.key === Qt.Key_Escape) files.viewing = null
                else if (e.key === Qt.Key_Left) files.beside(-1)
                else if (e.key === Qt.Key_Right) files.beside(1)
                return
            }
            if (ctrl && e.key === Qt.Key_A) files.all()
            else if (ctrl && e.key === Qt.Key_C) files.copy(false)
            else if (ctrl && e.key === Qt.Key_X) files.copy(true)
            else if (ctrl && e.key === Qt.Key_V) files.paste("")
            else if (ctrl && e.key === Qt.Key_F) search.take()
            else if (ctrl && e.key === Qt.Key_N && e.modifiers & Qt.ShiftModifier) files.act("folder")
            else if (e.key === Qt.Key_F2) files.rename()
            else if (e.key === Qt.Key_Delete) files.bin()
            else if (e.key === Qt.Key_Backspace) files.up()
            else if (e.key === Qt.Key_Escape) files.sel = ({})
            else if ((e.key === Qt.Key_Return || e.key === Qt.Key_Enter) && files.chosen.length === 1) files.open(files.chosen[0])
            else if ([Qt.Key_Left, Qt.Key_Right, Qt.Key_Up, Qt.Key_Down].indexOf(e.key) >= 0 && files.rows.length) {
                var step = e.key === Qt.Key_Left ? -1 : e.key === Qt.Key_Right ? 1 : e.key === Qt.Key_Up ? -cols : cols
                var to = files.cursor < 0 ? 0 : Math.max(0, Math.min(files.rows.length - 1, files.cursor + step))
                files.pick(to, e.modifiers & Qt.ShiftModifier)
                view.positionViewAtIndex(to, GridView.Contain)
            } else e.accepted = false
        }
    }

    Column {
        id: side
        x: 10; y: 6
        width: Math.min(200, Math.round(files.width * 0.26))
        spacing: 2
        Repeater {
            id: rail
            model: files.places
            NavItem {
                width: side.width
                icon: modelData.icon
                label: modelData.name
                on: files.place === modelData.path
                onClicked: files.go(modelData.path, modelData.path)
            }
        }
    }

    Pane {
        id: pane
        anchors.left: side.right; anchors.leftMargin: 10
        anchors.right: parent.right; anchors.rightMargin: 8
        anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.bottomMargin: 8
        back: files.deeper
        onWentBack: files.up()
        title: search.text ? "Search" : files.path === "bin" ? "Bin" : files.path === files.home() ? "My files" : files.path.substring(files.path.lastIndexOf("/") + 1).replace("usb:", "")
        actions: [
            Field {
                id: search
                width: Math.max(150, Math.min(280, pane.width - 330)); implicitHeight: 40
                icon: "search"; hint: "Search"; color: Theme.inset
                onTextChanged: if (files.path) { files.sel = ({}); typing.restart() }
                input.Keys.onEscapePressed: { text = ""; keys.forceActiveFocus() }
            },
            IconBtn { icon: files.listed ? "grid" : "list"; name: files.listed ? "Show as grid" : "Show as list"; onClicked: files.listed = !files.listed },
            IconBtn { id: sorter; icon: "sort"; name: "Sort"; onClicked: { var p = mapToItem(files, 0, height); files.context(p.x - 180, p.y + 4, null) } },
            IconBtn { visible: !files.usb && !files.inBin; icon: "plus"; name: "New"; onClicked: { var p = mapToItem(files, 0, height); menu.show(p.x - 180, p.y + 4, [{id: "folder", icon: "folder", label: "New folder"}, {id: "file", icon: "doc", label: "New text file"}]) } }
        ]
        Timer { id: typing; interval: 250; onTriggered: files.load() }

        Muted {
            id: banner
            visible: text !== ""
            x: 20; y: 8; width: parent.width - 40
            text: files.note || (files.usb ? "This is a USB drive. Copy what you need: it opens after your parent allows it." : files.inBin ? "Deleted files stay here until you restore them." : "")
            size: 13
        }

        GridView {
            id: view
            readonly property int cols: files.listed ? 1 : Math.max(1, Math.floor(width / 128))
            x: 12
            y: banner.visible ? banner.y + banner.height + 6 : 8
            width: parent.width - 24
            height: foot.y - y
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            interactive: contentHeight > height && !files.dragging
            cellWidth: Math.floor(width / cols)
            cellHeight: files.listed ? 46 : 134
            model: files.rows
            reuseItems: false
            MouseArea {
                parent: view.contentItem
                width: view.width; height: Math.max(view.contentHeight, view.height)
                z: -1
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                onPressed: function (m) { keys.forceActiveFocus(); files.sel = ({}); if (m.button === Qt.RightButton) { var p = mapToItem(files, m.x, m.y); files.context(p.x, p.y, null) } }
            }
            delegate: Item {
                id: tile
                width: view.cellWidth
                height: view.cellHeight
                readonly property bool picked: !!files.sel[modelData.path]
                readonly property bool cutAway: files.cutting && files.clip.indexOf(modelData.path) >= 0
                Accessible.role: Accessible.ListItem
                Accessible.name: modelData.name + ", " + files.kindWord(modelData)
                Rectangle {
                    anchors.fill: parent; anchors.margins: files.listed ? 1 : 3
                    radius: files.listed ? 14 : 18
                    color: tile.picked ? Theme.sel : hit.containsMouse ? Theme.tint(Theme.text, 0.06) : "transparent"
                }
                Item {   // the picture: a thumbnail, or the drawing for its kind
                    id: thumb
                    width: files.listed ? 34 : 104
                    height: files.listed ? 34 : 78
                    x: files.listed ? 12 : (tile.width - width) / 2
                    y: files.listed ? 6 : 12
                    opacity: tile.cutAway || modelData.locked ? 0.45 : 1
                    Art { visible: picture.status !== Image.Ready; anchors.centerIn: parent; size: files.listed ? 30 : 76; source: files.art(modelData) }
                    Image { id: picture; anchors.fill: parent; source: modelData.thumb; asynchronous: true; fillMode: Image.PreserveAspectFit; sourceSize: Qt.size(240, 180) }
                    Rectangle {
                        visible: modelData.kind === "video" && picture.status === Image.Ready && !files.listed
                        anchors.centerIn: parent; width: 30; height: 30; radius: 15; color: "#99000000"
                        Gl { anchors.centerIn: parent; size: 14; name: "play"; color: "#ffffff" }
                    }
                }
                Rectangle {   // waiting for a parent
                    visible: !!modelData.locked
                    x: thumb.x + thumb.width - width + (files.listed ? 4 : -10); y: thumb.y + thumb.height - height + (files.listed ? 2 : 2)
                    width: files.listed ? 18 : 28; height: width; radius: width / 2
                    color: Theme.streak
                    Gl { anchors.centerIn: parent; size: files.listed ? 11 : 16; name: "lock"; color: "#1c1200" }
                }
                Label {
                    x: files.listed ? 60 : 8
                    y: files.listed ? 14 : 96
                    width: files.listed ? tile.width - 320 : tile.width - 16
                    text: modelData.name; size: 12
                    horizontalAlignment: files.listed ? Text.AlignLeft : Text.AlignHCenter
                    elide: Text.ElideMiddle
                }
                Muted { visible: !files.listed; x: 8; y: 113; width: tile.width - 16; text: modelData.locked ? "Waiting" : modelData.kind === "folder" ? "" : files.span(modelData.size); size: 10; horizontalAlignment: Text.AlignHCenter }
                Muted { visible: files.listed; x: tile.width - 250; y: 15; width: 150; text: files.kindWord(modelData); size: 11; elide: Text.ElideRight; maximumLineCount: 1 }
                Muted { visible: files.listed; x: tile.width - 90; y: 15; width: 76; text: modelData.kind === "folder" ? "" : files.span(modelData.size); size: 11; horizontalAlignment: Text.AlignRight }
                MouseArea {
                    id: hit
                    anchors.fill: parent
                    hoverEnabled: true
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    preventStealing: true
                    property point down
                    onPressed: function (m) {
                        down = Qt.point(m.x, m.y)
                        if (m.button === Qt.RightButton) {
                            if (!tile.picked) files.pick(index, Qt.NoModifier)
                            var p = mapToItem(files, m.x, m.y)
                            files.context(p.x, p.y, modelData)
                        } else if (!tile.picked || m.modifiers) files.pick(index, m.modifiers)
                        else keys.forceActiveFocus()
                    }
                    onPositionChanged: function (m) {
                        if (!pressed || !(pressedButtons & Qt.LeftButton)) return
                        if (!files.dragging && Math.abs(m.x - down.x) + Math.abs(m.y - down.y) > 12 && !files.usb && !files.inBin) files.dragging = true
                        if (files.dragging) { var p = mapToItem(files, m.x, m.y); ghost.x = p.x + 8; ghost.y = p.y + 8 }
                    }
                    onReleased: function (m) {
                        if (files.dragging) { files.dragging = false; var p = mapToItem(files, m.x, m.y); files.dropAt(p.x, p.y) }
                        else if (m.button === Qt.LeftButton && !m.modifiers && files.chosen.length > 1) files.pick(index, Qt.NoModifier)
                    }
                    onDoubleClicked: function (m) { if (m.button === Qt.LeftButton) files.open(modelData) }
                }
            }
            footer: Muted { visible: files.more > 0; text: files.more + " more are not shown. Sort them into folders."; size: 12 }
        }
        Column {
            anchors.centerIn: view
            visible: files.rows.length === 0 && !files.usb
            spacing: 12
            Art { anchors.horizontalCenter: parent.horizontalCenter; size: 72; source: Theme.img("ftype", "folder", Theme.hex(Theme.line2)) }
            Muted { anchors.horizontalCenter: parent.horizontalCenter; text: search.text ? "Nothing by that name here." : files.inBin ? "The bin is empty." : "This folder is empty." }
        }
        Enter { id: slide; item: view; rise: 10; from: 1; time: 220 }

        // the path bar
        Item {
            id: foot
            y: parent.height - height
            width: parent.width
            height: 46
            Rectangle { width: parent.width; height: 1; color: Theme.line }
            Row {
                x: 12; anchors.verticalCenter: parent.verticalCenter
                spacing: 2
                Repeater {
                    model: files.path === "" ? [] : files.usb ? files.path.slice(4).split("/").map(function (n, i, a) { return {name: n, path: "usb:" + a.slice(0, i + 1).join("/")} }) : fb.crumbs(files.path)
                    Row {
                        spacing: 2
                        Gl { visible: index > 0; anchors.verticalCenter: parent.verticalCenter; size: 12; name: "chev"; color: Theme.text3 }
                        Tap {
                            width: crumb.implicitWidth + 18; height: 30; ringRadius: 15
                            Accessible.name: modelData.name
                            onClicked: files.go(modelData.path)
                            Rectangle { anchors.fill: parent; radius: 15; color: parent.hovered ? Theme.tint(Theme.text, 0.08) : "transparent" }
                            Label { id: crumb; anchors.centerIn: parent; text: modelData.name; size: 12; color: modelData.path === files.path ? Theme.text : Theme.text2 }
                        }
                    }
                }
            }
            Row {
                anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter
                spacing: 4
                Muted { visible: files.chosen.length > 0; anchors.verticalCenter: parent.verticalCenter; text: files.chosen.length + " chosen"; size: 12 }
                IconBtn { visible: files.chosen.length > 0 && !files.usb && !files.inBin; size: 34; icon: "copy"; name: "Copy"; onClicked: files.copy(false) }
                IconBtn { visible: files.chosen.length > 0 && !files.usb && !files.inBin; size: 34; icon: "cut"; name: "Cut"; onClicked: files.copy(true) }
                IconBtn { visible: files.chosen.length > 0 && !files.usb && !files.inBin; size: 34; icon: "trash"; name: "Move to bin"; onClicked: files.bin() }
                IconBtn { visible: files.chosen.length > 0 && files.inBin; size: 34; icon: "restore_bin"; name: "Restore"; onClicked: files.act("restore") }
                IconBtn { visible: files.clip.length > 0 && !files.usb && !files.inBin; size: 34; filled: true; icon: "paste"; name: "Paste"; onClicked: files.paste("") }
            }
        }

        // a picture or a text file, shown in place
        Rectangle {
            anchors.fill: parent
            visible: !!files.viewing
            radius: 20
            color: Theme.s2
            MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons }
            Row {
                x: 10; y: 12
                spacing: 8
                IconBtn { icon: "back"; name: "Back to the folder"; onClicked: { files.viewing = null; keys.forceActiveFocus() } }
                Label { anchors.verticalCenter: parent.verticalCenter; width: pane.width - 200; text: files.viewing ? files.viewing.name : ""; size: 16; elide: Text.ElideMiddle }
            }
            Row {
                anchors.right: parent.right; anchors.rightMargin: 10; y: 12
                visible: !!files.viewing && files.viewing.kind === "image"
                IconBtn { icon: "chevl"; name: "Previous picture"; onClicked: files.beside(-1) }
                IconBtn { icon: "chevr"; name: "Next picture"; onClicked: files.beside(1) }
            }
            Image {
                x: 16; y: 64; width: parent.width - 32; height: parent.height - 80
                visible: !!files.viewing && files.viewing.kind === "image"
                source: visible ? files.viewing.url : ""
                fillMode: Image.PreserveAspectFit
                asynchronous: true
                autoTransform: true
                sourceSize: Qt.size(1366, 768)
            }
            Scroll {
                x: 24; y: 64; width: parent.width - 40; height: parent.height - 80
                visible: !!files.viewing && files.viewing.kind !== "image"
                Text { width: parent.width; text: files.words; textFormat: Text.PlainText; wrapMode: Text.Wrap; color: Theme.text; font.family: files.viewing && files.viewing.kind === "code" ? "Geist Mono" : "Roboto"; font.pixelSize: 14 }
            }
        }
    }

    // a new name
    Rectangle {
        anchors.fill: parent
        visible: !!files.naming
        color: "#73000000"
        z: 90
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onClicked: files.naming = "" }
        Rectangle {
            anchors.centerIn: parent
            width: 380; height: 176; radius: 28
            color: Theme.s3
            MouseArea { anchors.fill: parent }
            Label { x: 24; y: 20; text: files.naming === "folder" ? "New folder" : files.naming === "file" ? "New text file" : "Rename"; size: 18 }
            Field { id: namer; x: 24; y: 60; width: parent.width - 48; hint: "Name"; color: Theme.inset; onAccepted: files.named(text); input.Keys.onEscapePressed: files.naming = "" }
            Row {
                anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 18
                spacing: 8
                Cta { small: true; ghost: true; label: "Cancel"; onClicked: files.naming = "" }
                Cta { small: true; label: files.naming === "folder" || files.naming === "file" ? "Create" : "Rename"; onClicked: files.named(namer.text) }
            }
        }
    }
    Menu { id: menu; onPicked: function (id) { files.act(id); if (!files.naming) keys.forceActiveFocus() } }
    Rectangle {
        id: ghost
        visible: files.dragging
        z: 95
        width: dragged.implicitWidth + 28; height: 32; radius: 16
        color: Theme.accent
        Label { id: dragged; anchors.centerIn: parent; text: files.chosen.length === 1 ? files.chosen[0].name : files.chosen.length + " items"; size: 12; color: Theme.accentText }
    }
}
