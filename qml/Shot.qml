// The capture bar over a picture of the screen: take a picture or start a recording of the whole screen, one
// window or an area. A picture is then shown to be cut and drawn on before it is saved in Files.
import QtQuick
import "."

Item {
    id: shot
    property string kind: "photo"   // or "video"
    property string mode: "full"    // "window", "area"
    property bool mic: false        // off until asked for
    property bool preview: false
    property rect area: Qt.rect(0, 0, 0, 0)
    readonly property bool hasWindow: M.shotWin.width > 4
    readonly property rect pick: mode === "window" ? M.shotWin : mode === "area" ? area : Qt.rect(0, 0, width, height)
    readonly property bool ready: pick.width > 3 && pick.height > 3
    focus: true

    // the preview
    property string tool: ""        // "draw" or "crop"
    property color pen: "#e5484d"
    property var strokes: []        // {c, p: [x, y, ...]} in the picture's own pixels
    property rect cut: Qt.rect(0, 0, 0, 0)

    function take() {
        if (!ready) return
        var x = Math.round(pick.x), y = Math.round(pick.y), w = Math.round(pick.width), h = Math.round(pick.height)
        if (kind === "video") sh.recordStart(x, y, w, h, mic)
        else if (sh.shotTake(x, y, w, h)) preview = true
    }
    function undo() { if (strokes.length) { var s = strokes.slice(0, -1); strokes = s; paper.requestPaint() } }
    function applyCut() {
        sh.shotCrop(strokes, Math.round(cut.x), Math.round(cut.y), Math.round(cut.width), Math.round(cut.height))
        strokes = []; cut = Qt.rect(0, 0, 0, 0); tool = ""; paper.requestPaint()
    }
    function save() { sh.shotStore(strokes) }
    Keys.onReturnPressed: preview ? save() : take()
    Keys.onEnterPressed: preview ? save() : take()
    Keys.onPressed: function (e) { if (preview && e.key === Qt.Key_Z && (e.modifiers & Qt.ControlModifier)) { undo(); e.accepted = true } }

    component Round: Tap {
        id: round
        property string glyph
        property string label
        property bool on: false
        width: 40; height: 40; ringRadius: 20
        Accessible.name: label
        Rectangle { anchors.fill: parent; radius: 20; color: round.on ? Theme.tonal : round.hovered ? Theme.s3 : Theme.s2 }
        Gl { anchors.centerIn: parent; size: 17; name: round.glyph; color: round.on ? Theme.tonalText : round.enabled ? Theme.text : Theme.text3 }
    }
    component Choice: Rectangle {
        id: choice
        property var options: []     // [value, icon, label]
        property string value
        property string disabled: ""
        signal chose(string v)
        width: seg.width + 8; height: 40; radius: 20; color: Theme.s2
        Row {
            id: seg
            x: 4; anchors.verticalCenter: parent.verticalCenter
            Repeater {
                model: choice.options
                Tap {
                    width: row.width + 22; height: 32; ringRadius: 16
                    enabled: modelData[0] !== choice.disabled
                    opacity: enabled ? 1 : 0.4
                    Accessible.name: modelData[2]
                    onClicked: choice.chose(modelData[0])
                    Rectangle { anchors.fill: parent; radius: 16; color: choice.value === modelData[0] ? Theme.tonal : parent.hovered ? Theme.s3 : "transparent" }
                    Row {
                        id: row; anchors.centerIn: parent; spacing: 6
                        Gl { anchors.verticalCenter: parent.verticalCenter; size: 15; name: modelData[1]; color: choice.value === modelData[0] ? Theme.tonalText : Theme.text }
                        Label { anchors.verticalCenter: parent.verticalCenter; text: modelData[2]; size: 13; color: choice.value === modelData[0] ? Theme.tonalText : Theme.text }
                    }
                }
            }
        }
    }
    component Dock: Rectangle {
        default property alias items: tools.data
        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height - height - 72
        width: tools.width + 16; height: 56; radius: 28
        color: Theme.s1
        border.width: 1; border.color: Theme.line
        MouseArea { anchors.fill: parent }
        Row { id: tools; x: 8; anchors.verticalCenter: parent.verticalCenter; spacing: 8 }
    }

    // ---------- choosing ----------
    Item {
        anchors.fill: parent
        visible: !shot.preview
        Image { anchors.fill: parent; source: shot.preview ? "" : "image://shot/" + M.shot; cache: false }
        // everything outside the choice is dimmed
        Item {
            anchors.fill: parent
            visible: shot.mode !== "full"
            readonly property rect p: shot.ready ? shot.pick : Qt.rect(0, 0, 0, 0)
            Rectangle { width: parent.width; height: parent.p.y; color: "#80000000" }
            Rectangle { y: parent.p.y + parent.p.height; width: parent.width; height: parent.height - y; color: "#80000000" }
            Rectangle { y: parent.p.y; width: parent.p.x; height: parent.p.height; color: "#80000000" }
            Rectangle { x: parent.p.x + parent.p.width; y: parent.p.y; width: parent.width - x; height: parent.p.height; color: "#80000000" }
        }
        Rectangle { visible: shot.ready; x: shot.pick.x; y: shot.pick.y; width: shot.pick.width; height: shot.pick.height; color: "transparent"; border.width: 2; border.color: shot.kind === "video" ? "#ff4d57" : "#ffffff" }

        MouseArea {
            anchors.fill: parent
            cursorShape: shot.mode === "area" ? Qt.CrossCursor : Qt.ArrowCursor
            property point from
            onPressed: function (m) { from = Qt.point(m.x, m.y); if (shot.mode === "area") shot.area = Qt.rect(m.x, m.y, 0, 0) }
            onPositionChanged: function (m) { if (pressed && shot.mode === "area") shot.area = Qt.rect(Math.min(from.x, m.x), Math.min(from.y, m.y), Math.abs(m.x - from.x), Math.abs(m.y - from.y)) }
        }

        Rectangle {   // what to do, while nothing is chosen yet
            visible: shot.mode === "area" && !shot.ready
            anchors.horizontalCenter: parent.horizontalCenter; y: parent.height / 2 - 20
            width: tip.implicitWidth + 32; height: 40; radius: 20; color: Theme.s2
            Label { id: tip; anchors.centerIn: parent; text: "Drag to choose an area"; size: 13 }
        }

        Dock {
            Round { glyph: "close"; label: "Close"; onClicked: sh.shotCancel() }
            Choice { options: [["photo", "camera", "Photo"], ["video", "play", "Video"]]; value: shot.kind; onChose: function (v) { shot.kind = v } }
            Choice {
                options: [["full", "screen", "Screen"], ["window", "window", "Window"], ["area", "crop", "Area"]]
                value: shot.mode; disabled: shot.hasWindow ? "" : "window"
                onChose: function (v) { shot.mode = v }
            }
            Round { visible: shot.kind === "video"; glyph: shot.mic ? "mic" : "micoff"; label: shot.mic ? "Microphone on" : "Microphone off"; on: shot.mic; onClicked: shot.mic = !shot.mic }
            Cta { label: shot.kind === "video" ? "Record" : "Capture"; icon: shot.kind === "video" ? "play" : "camera"; enabled: shot.ready; onClicked: shot.take() }
        }
    }

    // ---------- the picture, before it is saved ----------
    Item {
        anchors.fill: parent
        visible: shot.preview
        Rectangle { anchors.fill: parent; color: "#0b0e13" }
        MouseArea { anchors.fill: parent }
        Label { anchors.horizontalCenter: parent.horizontalCenter; y: 22; color: "#c7cfda"; size: 13
            text: shot.tool === "crop" ? "Drag over the part to keep, then press Cut" : shot.tool === "draw" ? "Drag on the picture to draw" : "Draw on it or cut it, then save it in Files" }

        Image {
            id: picture
            source: shot.preview ? "image://shot/" + M.shot : ""
            cache: false
            readonly property real fit: implicitWidth > 0 ? Math.min(1, (shot.width - 120) / implicitWidth, (shot.height - 200) / implicitHeight) : 1
            width: Math.round(implicitWidth * fit); height: Math.round(implicitHeight * fit)
            anchors.horizontalCenter: parent.horizontalCenter
            y: Math.round(56 + (shot.height - 200 - height) / 2)
            smooth: true
            onStatusChanged: paper.requestPaint()

            Canvas {
                id: paper
                anchors.fill: parent
                property var live: null
                onPaint: {
                    var g = getContext("2d")
                    g.reset()
                    var all = live ? shot.strokes.concat([live]) : shot.strokes
                    g.lineCap = "round"; g.lineJoin = "round"; g.lineWidth = Math.max(1.5, 4 * picture.fit)
                    for (var i = 0; i < all.length; i++) {
                        var p = all[i].p
                        g.strokeStyle = all[i].c
                        g.beginPath(); g.moveTo(p[0] * picture.fit, p[1] * picture.fit)
                        for (var k = 2; k < p.length; k += 2) g.lineTo(p[k] * picture.fit, p[k + 1] * picture.fit)
                        g.stroke()
                    }
                }
            }
            MouseArea {
                anchors.fill: parent
                enabled: shot.tool !== ""
                cursorShape: shot.tool !== "" ? Qt.CrossCursor : Qt.ArrowCursor
                property point from
                function at(v, most) { return Math.round(Math.max(0, Math.min(most, v)) / picture.fit) }
                onPressed: function (m) {
                    from = Qt.point(at(m.x, width), at(m.y, height))
                    if (shot.tool === "draw") paper.live = {c: "" + shot.pen, p: [from.x, from.y, from.x + 1, from.y]}
                    else shot.cut = Qt.rect(from.x, from.y, 0, 0)
                }
                onPositionChanged: function (m) {
                    var x = at(m.x, width), y = at(m.y, height)
                    if (shot.tool === "draw" && paper.live) { paper.live.p.push(x, y); paper.requestPaint() }
                    else if (shot.tool === "crop") shot.cut = Qt.rect(Math.min(from.x, x), Math.min(from.y, y), Math.abs(x - from.x), Math.abs(y - from.y))
                }
                onReleased: if (paper.live) { shot.strokes = shot.strokes.concat([paper.live]); paper.live = null; paper.requestPaint() }
            }
            Rectangle {
                visible: shot.tool === "crop" && shot.cut.width > 3
                x: shot.cut.x * picture.fit; y: shot.cut.y * picture.fit
                width: shot.cut.width * picture.fit; height: shot.cut.height * picture.fit
                color: "transparent"; border.width: 2; border.color: "#ffffff"
            }
        }

        Dock {
            Round { glyph: "trash"; label: "Throw away"; onClicked: sh.shotCancel() }
            Round { glyph: "pen"; label: "Draw"; on: shot.tool === "draw"; onClicked: shot.tool = shot.tool === "draw" ? "" : "draw" }
            Row {
                visible: shot.tool === "draw"
                anchors.verticalCenter: parent.verticalCenter; spacing: 4
                Repeater {
                    model: ["#e5484d", "#ffd43b", "#3b82f6", "#111111"]
                    Tap {
                        width: 28; height: 40; ringRadius: 14
                        Accessible.name: ["Red", "Yellow", "Blue", "Black"][index] + " pen"
                        onClicked: shot.pen = modelData
                        Rectangle { anchors.centerIn: parent; width: "" + shot.pen === modelData ? 24 : 18; height: width; radius: width / 2; color: modelData; border.width: 2; border.color: "" + shot.pen === modelData ? Theme.text : Theme.line }
                    }
                }
            }
            Round { glyph: "back"; label: "Undo the last line"; enabled: shot.strokes.length > 0; onClicked: shot.undo() }
            Round { glyph: "crop"; label: "Cut"; on: shot.tool === "crop"; onClicked: { shot.tool = shot.tool === "crop" ? "" : "crop"; shot.cut = Qt.rect(0, 0, 0, 0) } }
            Cta { visible: shot.tool === "crop"; ghost: true; label: "Cut"; enabled: shot.cut.width > 3 && shot.cut.height > 3; onClicked: shot.applyCut() }
            Cta { label: "Save"; icon: "check"; onClicked: shot.save() }
        }
    }
}
