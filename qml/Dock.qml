// The dock is a tab of the bottom bezel: rounded on top, curving into the bezel at both ends.
import QtQuick
import "."

Item {
    id: dock
    readonly property real edge: M.fs ? 0 : 12
    // full screen tucks it away; the pointer at the bottom edge brings it back
    property bool out: false
    readonly property bool tucked: M.fs && !out
    onTuckedChanged: tucked ? mask.restart() : (mask.stop(), sh.dockTuck(false))
    Timer { id: mask; interval: 480; onTriggered: if (dock.tucked) sh.dockTuck(true) }
    Timer { id: leave; interval: 450; onTriggered: dock.out = false }
    HoverHandler { onHoveredChanged: hovered ? (leave.stop(), dock.out = true) : leave.restart() }

    Item {
        id: tab
        width: row.width + 20
        x: Math.round((dock.width - width) / 2)
        y: dock.tucked ? dock.height : M.fs ? 11 : 0
        height: dock.height - (M.fs ? 11 : 0)
        opacity: M.launcher ? 0 : 1
        Behavior on opacity { NumberAnimation { duration: 180 } }
        Behavior on y { NumberAnimation { duration: 450; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
        Panel { anchors.fill: parent; r: 24; tl: true; tr: true }
        Flare { x: -20; y: tab.height - dock.edge - 20 }
        Flare { x: tab.width; y: tab.height - dock.edge - 20; mirror: true }
        Row {
            id: row
            x: 10
            y: (64 - height) / 2
            spacing: 6
            Repeater {
                model: ["rewards", "academic", "ilm", "build", "arena", "quran", "code", "terminal", "browser", "files", "notes", "screentime", "settings"]
                Tap {
                    width: 46; height: 46; ringRadius: 16
                    onClicked: sh.open(modelData)
                    Art {
                        anchors.centerIn: parent
                        size: 42
                        source: Theme.img("app", modelData)
                        scale: parent.hovered ? 1.12 : 1
                        anchors.verticalCenterOffset: parent.hovered ? -5 : 0
                        Behavior on scale { NumberAnimation { duration: 250; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
                        Behavior on anchors.verticalCenterOffset { NumberAnimation { duration: 250; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
                    }
                }
            }
            Rectangle { width: 1; height: 28; color: Theme.line2; anchors.verticalCenter: parent.verticalCenter }
            Tap {
                width: 110; height: 44; anchors.verticalCenter: parent.verticalCenter
                onClicked: sh.launcher()
                Rectangle { anchors.fill: parent; radius: 22; color: parent.hovered ? Qt.lighter(Theme.s2, 1.2) : Theme.s2 }
                Gl { x: 16; anchors.verticalCenter: parent.verticalCenter; name: "search"; color: Theme.text2 }
                Muted { x: 46; anchors.verticalCenter: parent.verticalCenter; text: "Search"; size: 15 }
            }
        }
    }
}
