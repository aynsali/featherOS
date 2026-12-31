// The dock is a tab of the bottom bezel: 64 px above it, rounded on top, curving into the bezel at both ends.
import QtQuick
import "."

Item {
    id: dock
    readonly property real edge: M.fs ? 0 : 12
    // full screen and maximised windows put it away; the pointer at the bottom edge brings it back
    property bool out: false
    readonly property bool tucked: M.fs && !out
    readonly property var pinned: ["rewards", "academic", "ilm", "build", "quran", "code", "terminal", "browser", "music", "files"]
    readonly property var shown: pinned.concat((M.running || []).filter(function (a) { return pinned.indexOf(a) < 0 }))
    onTuckedChanged: tucked ? mask.restart() : (mask.stop(), fit())
    onEdgeChanged: fit()
    function fit() { if (tucked && !mask.running) sh.dockTuck(true); else sh.dockShape(Math.ceil(tab.width), over.hovered) }
    Component.onCompleted: Qt.callLater(fit)
    Timer { id: mask; interval: 480; onTriggered: if (dock.tucked) sh.dockTuck(true) }
    Timer { id: leave; interval: 450; onTriggered: dock.out = false }
    HoverHandler {
        id: over
        onHoveredChanged: {
            hovered ? (leave.stop(), dock.out = true) : leave.restart()
            if (!dock.tucked) dock.fit()
        }
    }

    Item {
        id: tab
        width: row.width + 20
        onWidthChanged: Qt.callLater(dock.fit)
        x: Math.round((dock.width - width) / 2)
        height: 63 + dock.edge
        y: dock.tucked ? dock.height + 4 : dock.height - height
        opacity: M.launcher ? 0 : 1
        Behavior on opacity { NumberAnimation { duration: 180 } }
        Behavior on y { NumberAnimation { duration: 450; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
        Panel { width: parent.width; height: parent.height + 24; r: 24; tl: true; tr: true }   // the spring never lifts it off the edge
        Flare { x: -20; y: tab.height - dock.edge - 20 }
        Flare { x: tab.width; y: tab.height - dock.edge - 20; mirror: true }
        Row {
            id: row
            x: 10
            y: 6
            spacing: 6
            Repeater {
                model: dock.shown
                Tap {
                    id: dk
                    width: 48; height: 52; ringRadius: 16
                    onClicked: sh.open(modelData)
                    Art {
                        anchors.centerIn: parent
                        size: 48
                        source: Theme.img("app", modelData)
                        scale: dk.hovered ? 1.14 : 1
                        anchors.verticalCenterOffset: dk.hovered ? -8 : 0
                        Behavior on scale { NumberAnimation { duration: 280; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.fast } }
                        Behavior on anchors.verticalCenterOffset { NumberAnimation { duration: 280; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.fast } }
                    }
                    Rectangle {   // open just now
                        visible: (M.running || []).indexOf(modelData) >= 0 || (modelData === "music" && !!M.track)
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: parent.height; width: 5; height: 5; radius: 2.5; color: Theme.accent
                    }
                    Rectangle {   // its name, above the dock
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: dk.hovered ? -40 : -32
                        width: tip.implicitWidth + 20; height: 26; radius: 13
                        color: Theme.frame
                        border.color: Theme.line2
                        opacity: dk.hovered ? 1 : 0
                        visible: opacity > 0.01
                        Behavior on opacity { NumberAnimation { duration: 160 } }
                        Behavior on y { NumberAnimation { duration: 250; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
                        Label { id: tip; anchors.centerIn: parent; text: (Theme.apps[modelData] || [""])[0]; size: 12; font.weight: Font.DemiBold }
                    }
                }
            }
            Item { width: 13; height: 52; Rectangle { anchors.centerIn: parent; width: 1; height: 28; color: Theme.line2 } }
            Tap {
                width: 228; height: 44; anchors.verticalCenter: parent.verticalCenter; ringRadius: 22
                onClicked: sh.launcher()
                Rectangle { anchors.fill: parent; radius: 22; color: parent.hovered ? Theme.s2 : Theme.s1; border.color: Theme.line }
                Gl { x: 16; anchors.verticalCenter: parent.verticalCenter; size: 14; name: "search"; color: Theme.text2 }
                Muted { x: 40; anchors.verticalCenter: parent.verticalCenter; text: "Search apps"; size: 14 }
                Rectangle {
                    anchors.right: parent.right; anchors.rightMargin: 8; anchors.verticalCenter: parent.verticalCenter
                    width: key.implicitWidth + 14; height: 24; radius: 8; color: Theme.s2
                    Label { id: key; anchors.centerIn: parent; text: "Super Space"; size: 10.5; color: Theme.text3 }
                }
            }
        }
    }
}
