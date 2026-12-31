// Volume and brightness: a drawer born from the left bezel when the pointer rests on that edge.
import QtQuick
import "."

Item {
    id: osd
    property bool open: false
    property var vol               // null when this computer has none
    property var bright
    property real t: 0             // 0 closed, 1 open
    readonly property real edge: M.fs ? 0 : 12

    function show() {
        closing.stop()
        closing.interval = 700
        if (open && !leaving.running) return
        leaving.stop()
        open = true
        sh.osdShape(true)
        sh.call("sys.volume", {}, function (ok, d) { osd.vol = ok ? d : null })
        sh.call("brightness", {}, function (ok, d) { osd.bright = ok ? d : null })
        leaving.stop()
        arriving.restart()
    }
    NumberAnimation { id: arriving; target: osd; property: "t"; to: 1; duration: 450; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring }
    SequentialAnimation {
        id: leaving
        NumberAnimation { target: osd; property: "t"; to: 0; duration: 230; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.ease }
        ScriptAction { script: { osd.open = false; sh.osdShape(false) } }
    }
    Timer {
        id: closing
        interval: 700
        onTriggered: {
            closing.interval = 700
            if (pointer.hovered || loud.held || light.held) return
            leaving.restart()
        }
    }
    Connections {
        target: sh
        ignoreUnknownSignals: true
        function onKeyLevel(kind, level) {
            osd.show()
            if (kind === "sound") osd.vol = level === undefined ? null : level
            else osd.bright = level === undefined ? null : level
            closing.interval = 1600
            closing.restart()
        }
    }
    HoverHandler { id: pointer; onHoveredChanged: hovered ? osd.show() : closing.restart() }

    component Level: Column {
        id: lv
        property var value
        property int low: 0
        property string icon
        property string op
        readonly property bool held: drag.pressed
        readonly property bool there: typeof value === "number"
        signal moved(int v)
        spacing: 10
        opacity: there ? 1 : 0.35
        Rectangle {
            width: 26; height: 170; radius: 13
            color: Theme.s2
            Rectangle {
                anchors.bottom: parent.bottom
                width: 26; radius: 13
                height: lv.there ? 26 + 144 * (lv.value - lv.low) / (100 - lv.low) : 0
                color: Theme.accent
            }
            MouseArea {
                id: drag
                anchors.fill: parent
                enabled: lv.there
                preventStealing: true
                function at(y) { var v = Math.round(lv.low + Math.max(0, Math.min(1, (157 - y) / 144)) * (100 - lv.low)); if (v !== Math.round(lv.value)) lv.moved(v) }
                onPressed: function (m) { at(m.y) }
                onPositionChanged: function (m) { if (pressed) at(m.y) }
                onReleased: if (!pointer.hovered) closing.restart()
            }
        }
        Gl { anchors.horizontalCenter: parent.horizontalCenter; size: 18; name: lv.icon; color: Theme.text2 }
    }

    Item {
        x: osd.edge
        width: parent.width - x
        height: parent.height
        clip: true                 // it slides out from under the bezel, never over it
        visible: osd.t > 0.001
        Item {
            id: drawer
            x: Math.round((osd.t - 1) * width)
            y: Math.round((parent.height - height) / 2)
            width: 104
            height: 230
            Shadow { anchors.fill: parent; r: 36; opacity: Math.min(1, osd.t) }
            Panel { anchors.fill: parent; r: 36; tr: true; br: true }
            // the spring goes a little past open; this keeps it joined to the bezel while it does
            Rectangle { x: -20; width: 20; height: parent.height; color: Theme.frame }
            Row {
                x: 28 - osd.edge; y: 16
                spacing: 10
                Level { id: loud; value: osd.vol; icon: "vol"; op: "sys.volume"; onMoved: function (v) { osd.vol = v; sh.call("sys.volume", {value: v}, function () {}) } }
                Level { id: light; value: osd.bright; low: 10; icon: "sun"; op: "brightness"; onMoved: function (v) { osd.bright = v; sh.call("brightness", {value: v}, function () {}) } }
            }
        }
        Flare { mirror: true; atLeft: true; grow: Math.max(0, Math.min(1, osd.t)); x: 0; y: drawer.y - 20 }
        Flare { mirror: true; atLeft: true; below: true; grow: Math.max(0, Math.min(1, osd.t)); x: 0; y: drawer.y + drawer.height }
    }
}
