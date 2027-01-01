// The launcher floats above the shelf: a search field and every app. Arrows and Enter work.
import QtQuick
import "."

Rectangle {
    id: launch
    color: Theme.s1
    radius: 24
    property var all: []
    property int sel: 0
    readonly property var found: all.filter(function (a) { return (a.name + " " + a.sub).toLowerCase().indexOf(query.text.toLowerCase()) >= 0 }).slice(0, 60)

    function run(a) { if (!a) return; sh.panelClose(); a.desktop ? sh.launch(a.id) : sh.open(a.id) }
    Component.onCompleted: {
        all = Object.keys(Theme.apps).filter(Theme.allowed).map(function (k) { return {id: k, name: Theme.apps[k][0], sub: Theme.apps[k][1]} }).concat(sh.appList())
        query.take()
    }

    Field {
        id: query
        x: 16; y: 16
        width: parent.width - 32
        implicitHeight: 48
        hint: "Search your apps"
        icon: "search"
        onTextChanged: { launch.sel = 0; grid.positionViewAtBeginning() }
        onAccepted: launch.run(launch.found[launch.sel])
        function move(by) { launch.sel = Math.max(0, Math.min(launch.found.length - 1, launch.sel + by)); grid.positionViewAtIndex(launch.sel, GridView.Contain) }
        input.Keys.onDownPressed: query.move(grid.cols)
        input.Keys.onUpPressed: query.move(-grid.cols)
        input.Keys.onRightPressed: function (e) { if (input.cursorPosition === input.length) query.move(1); else e.accepted = false }
        input.Keys.onLeftPressed: function (e) { if (input.cursorPosition === 0) query.move(-1); else e.accepted = false }
    }
    GridView {
        id: grid
        readonly property int cols: Math.max(1, Math.floor((launch.width - 32) / 112))
        x: 16; y: 80
        readonly property int rows: Math.max(1, Math.floor((launch.height - 92) / cellHeight))   // whole rows only
        property int turned: 0
        width: cellWidth * cols
        height: rows * cellHeight
        interactive: false              // it moves a whole row at a time
        function step(by) { contentY = Math.max(0, Math.min(Math.ceil(count / cols) - rows, Math.round(contentY / cellHeight) + by)) * cellHeight }
        WheelHandler {
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            onWheel: function (e) {
                grid.turned += e.angleDelta.y
                while (grid.turned >= 120) { grid.step(-1); grid.turned -= 120 }
                while (grid.turned <= -120) { grid.step(1); grid.turned += 120 }
            }
        }
        cellWidth: Math.floor((launch.width - 32) / cols)
        cellHeight: 98
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        model: launch.found
        delegate: Tap {
            width: grid.cellWidth
            height: grid.cellHeight
            ringRadius: 18
            onClicked: launch.run(modelData)
            onEntered: launch.sel = index
            Rectangle { anchors.fill: parent; anchors.margins: 3; radius: 18; color: index === launch.sel ? Theme.s3 : "transparent" }
            Art { y: 14; anchors.horizontalCenter: parent.horizontalCenter; size: 48; source: Theme.img("app", modelData.desktop ? "program" : modelData.id) }
            Label { x: 8; y: 70; width: parent.width - 16; horizontalAlignment: Text.AlignHCenter; text: modelData.name; size: 12; elide: Text.ElideRight }
        }
    }
    Rectangle {   // where you are, when there are more rows than fit
        readonly property int all: Math.ceil(grid.count / grid.cols)
        visible: all > grid.rows
        x: launch.width - 9; width: 4; radius: 2; color: Theme.line2
        height: visible ? Math.round(grid.height * grid.rows / all) : 0
        y: grid.y + (visible ? Math.round(grid.height * (grid.contentY / grid.cellHeight) / all) : 0)
    }
    Muted { visible: launch.found.length === 0; anchors.horizontalCenter: parent.horizontalCenter; y: 120; text: "No app by that name." }
}
