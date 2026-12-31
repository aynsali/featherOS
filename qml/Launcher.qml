import QtQuick
import "."

Item {
    id: launch
    // t runs from the dock's shape (0) to the full launcher (1)
    property real t: 0
    readonly property real band: M.fs ? 0 : 12
    readonly property real fromH: 63 + band
    readonly property real fromW: Math.min(M.dockw, width - 40)
    readonly property real fullW: Math.min(540, width - 40)
    readonly property real fullH: height - 20
    property var all: []
    property int sel: 0
    readonly property var found: all.filter(function (a) { return (a.name + " " + a.sub).toLowerCase().indexOf(query.text.toLowerCase()) >= 0 }).slice(0, 40)

    function fill() {
        all = Object.keys(Theme.apps).map(function (k) { return {id: k, name: Theme.apps[k][0], sub: Theme.apps[k][1]} }).concat(sh.appList())
    }
    function run(a) { if (!a) return; sh.launcherClose(); a.desktop ? sh.launch(a.id) : sh.open(a.id) }
    Connections {
        target: sh
        function onShown() { launch.fill(); query.text = ""; launch.sel = 0; list.positionViewAtBeginning(); query.take(); shrink.stop(); grow.restart() }
        function onLauncherHiding() { grow.stop(); shrink.restart() }
    }
    NumberAnimation { id: grow; target: launch; property: "t"; to: 1; duration: 500; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring }
    SequentialAnimation {
        id: shrink
        NumberAnimation { target: launch; property: "t"; to: 0; duration: 280; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.ease }
        ScriptAction { script: sh.launcherHidden() }
    }
    MouseArea { anchors.fill: parent; onClicked: sh.launcherClose() }
    Shadow { x: panel.x; y: panel.y; width: panel.width; height: Math.max(0, panel.height - launch.band - 24); r: panel.r; opacity: Math.min(1, launch.t) }
    Flare { opacity: panel.opacity; x: panel.x - 20; y: launch.height - launch.band - 20 }
    Flare { opacity: panel.opacity; x: panel.x + panel.width; y: launch.height - launch.band - 20; mirror: true }
    Panel {
        id: panel
        opacity: Math.min(1, launch.t * 4)  // at rest it is the dock's pill again, so it clears away
        width: launch.fromW + (launch.fullW - launch.fromW) * launch.t
        height: Math.max(0, launch.fromH + (launch.fullH - launch.fromH) * launch.t)
        x: (launch.width - width) / 2
        y: launch.height - height
        r: 24 + 6 * Math.max(0, Math.min(1, launch.t))
        tl: true
        tr: true
        clip: true
        MouseArea { anchors.fill: parent }
        Item {
            width: launch.fullW
            height: launch.fullH
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            opacity: Math.max(0, Math.min(1, launch.t * 1.6 - 0.2))
        ListView {
            id: list
            anchors.fill: parent
            anchors.margins: 14
            anchors.bottomMargin: 68
            clip: true
            spacing: 2
            boundsBehavior: Flickable.StopAtBounds
            model: launch.found
            delegate: Tap {
                width: list.width
                height: 54
                ringRadius: 17
                onClicked: launch.run(modelData)
                onEntered: launch.sel = index
                Rectangle { anchors.fill: parent; radius: 17; color: index === launch.sel ? Theme.s2 : "transparent" }
                Art { x: 12; anchors.verticalCenter: parent.verticalCenter; size: 34; source: Theme.img("app", modelData.desktop ? "program" : modelData.id) }
                Column {
                    x: 58
                    width: parent.width - 70
                    anchors.verticalCenter: parent.verticalCenter
                    Label { width: parent.width; text: modelData.name; size: 14; font.weight: Font.DemiBold; elide: Text.ElideRight }
                    Muted { width: parent.width; text: modelData.sub; size: 12; elide: Text.ElideRight; wrapMode: Text.NoWrap }
                }
            }
        }
        Field {
            id: query
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 14
            radius: 22
            hint: "Search apps"
            icon: "search"
            onTextChanged: { launch.sel = 0; list.positionViewAtBeginning() }
            onAccepted: launch.run(launch.found[launch.sel])
            input.Keys.onDownPressed: { launch.sel = Math.min(launch.found.length - 1, launch.sel + 1); list.positionViewAtIndex(launch.sel, ListView.Contain) }
            input.Keys.onUpPressed: { launch.sel = Math.max(0, launch.sel - 1); list.positionViewAtIndex(launch.sel, ListView.Contain) }
        }
        }
    }
}
