// The pop-up that grows out of the right bar, joined to it with no border.
import QtQuick
import "."

Item {
    id: popup
    property string kind: ""
    property bool open: false
    property real grown: 0             // how far it has come out of the bar
    property bool gliding: false       // moves between icons only when it is already out
    property real anchorY: 100
    property var data_: undefined      // undefined while looking
    property var passFor: null
    readonly property real full: 300

    Connections {
        target: sh
        function onPopChanged(kind, y) {
            popup.passFor = null
            if (!kind) {
                if (!popup.open) return
                popup.open = false
                grow.stop()
                shrink.restart()
                return
            }
            var wasOut = popup.grown > 0
            popup.gliding = wasOut
            popup.open = true
            if (popup.kind !== kind) popup.data_ = undefined
            popup.kind = kind
            popup.anchorY = y
            popup.load(kind)
            shrink.stop()
            grow.restart()
            popIn.restart()
            if (!wasOut) Qt.callLater(function () { popup.gliding = true })
        }
    }
    NumberAnimation { id: grow; target: popup; property: "grown"; to: popup.full; duration: 450; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring }
    SequentialAnimation {
        id: shrink
        NumberAnimation { target: popup; property: "grown"; to: 0; duration: 230; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.ease }
        ScriptAction { script: { popup.kind = ""; popup.gliding = false; sh.popHidden() } }
    }
    function load(k) {
        if (k === "wifi") wifi.load()
        else if (k === "bt") bt.load()
        else if (k === "sound" || k === "display") level.load()
    }


    readonly property real wanted: content.height + 32
    readonly property real edge: M.fs ? 0 : 12
    // it joins the top or bottom bezel only when it would reach it anyway
    readonly property bool atTop: anchorY - wanted / 2 < edge + 22
    readonly property bool atBottom: !atTop && anchorY + wanted / 2 > height - edge - 22
    readonly property real tall: Math.min(wanted + (atTop || atBottom ? edge : 0), height - 40)
    readonly property real boxTop: atTop ? 0 : atBottom ? height - tall : anchorY - tall / 2
    property real by: boxTop
    property real bh: tall
    Behavior on by { enabled: popup.gliding; NumberAnimation { duration: 450; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
    Behavior on bh { enabled: popup.gliding; NumberAnimation { duration: 450; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
    onByChanged: shape()
    onBhChanged: shape()
    onKindChanged: shape()
    function shape() { if (kind) Qt.callLater(function () { sh.popShape(popup.atTop ? 0 : Math.floor(popup.by - 24), popup.atBottom ? popup.height : Math.ceil(popup.by + popup.bh + 24)) }) }

    Item {
        anchors.fill: parent
        visible: popup.kind !== ""
        MouseArea { anchors.fill: parent; z: 5; enabled: !popup.open }  // nothing is pressed while it goes away
        // inside curves: against the bar, or against the top or bottom bezel when it sits there.
        // They grow with the panel, so bezel and pop-up are one shape from the first frame.
        readonly property real join: Math.min(1, popup.grown / 24)
        Flare { visible: !popup.atTop; grow: parent.join; x: parent.width - 20; y: box.y - 20 }
        Flare { visible: !popup.atBottom; grow: parent.join; x: parent.width - 20; y: box.y + box.height; below: true }
        Flare { visible: popup.atTop; atLeft: false; grow: parent.join; x: box.x - 20; y: popup.edge; below: true }
        Flare { visible: popup.atBottom; grow: parent.join; x: box.x - 20; y: parent.height - popup.edge - 20 }
        Shadow { x: box.x; y: box.y; width: box.width; height: box.height; r: box.r; opacity: Math.min(1, popup.grown / popup.full) }
        Panel {
            id: box
            x: parent.width - width
            y: Math.round(popup.by)
            width: Math.max(0, Math.round(popup.grown))
            height: Math.round(popup.bh)
            tl: !popup.atTop && width > 2 * r
            bl: !popup.atBottom && width > 2 * r
            r: Math.min(24, width / 2)
            clip: true
            Flickable {
                x: box.width - width - 16
                y: 16 + (popup.atTop ? popup.edge : 0)
                width: popup.full - 32
                height: Math.max(0, box.height - 32 - (popup.atTop || popup.atBottom ? popup.edge : 0))
                clip: true
                contentHeight: content.height
                boundsBehavior: Flickable.StopAtBounds
                transform: Translate { id: nudge }
                ParallelAnimation {
                    id: popIn
                    NumberAnimation { target: nudge; property: "x"; from: 14; to: 0; duration: 350; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.ease }
                    NumberAnimation { target: content; property: "opacity"; from: 0; to: 1; duration: 300 }
                }
                Column {
                    id: content
                    width: parent.width
                    spacing: 10
                    Label {
                        text: ({wifi: "Wi-Fi", bt: "Bluetooth", sound: "Sound", display: "Display", batt: "Battery", power: "Power", spaces: "Workspaces", parent: "Your parent"})[popup.kind] || ""
                        size: 16; font.weight: Font.DemiBold
                    }
                    WifiPanel { id: wifi; visible: popup.kind === "wifi"; width: content.width; onWantsKeys: sh.popKeys() }
                    BtPanel { id: bt; visible: popup.kind === "bt"; width: content.width }
                    LevelSlide { id: level; visible: popup.kind === "sound" || popup.kind === "display"; width: content.width; kind: popup.kind === "display" ? "display" : "sound" }
                    Walls { visible: popup.kind === "display"; width: content.width }
                    DarkSwitch { visible: popup.kind === "display"; width: content.width }
                    FullScreenSwitch { visible: popup.kind === "display"; width: content.width }

                    ListItem {
                        visible: popup.kind === "batt"
                        width: content.width; enabled: false
                        icon: "batt"; title: M.batt + "%"; sub: M.charging ? "Charging" : "On battery"
                    }

                    PowerList { visible: popup.kind === "power"; width: content.width; onChosen: sh.popClose() }

                    // Workspaces
                    Repeater {
                        model: popup.kind === "spaces" ? Theme.spaces : []
                        ListItem {
                            width: content.width
                            icon: modelData[0]; title: modelData[1]; on: M.ws === index
                            sub: Theme.shelves[index].map(function (a) { return Theme.apps[a][0] }).join(", ") || "Your day"
                            onClicked: { var n = index; sh.popClose(); sh.workspace(n) }
                        }
                    }

                    // Parent
                    ListItem {
                        visible: popup.kind === "parent"
                        width: content.width; enabled: false
                        icon: "shield"; title: S.parent_online ? "Dashboard is open now" : "Dashboard is not open"; sub: "No screen viewing, no key logging"
                    }
                    Cta { visible: popup.kind === "parent"; small: true; label: "See what they can do"; onClicked: sh.open("parent") }
                    Cta {
                        visible: ["wifi", "bt", "sound", "display", "power"].indexOf(popup.kind) >= 0
                        small: true; ghost: true; label: "All settings"
                        onClicked: { var k = popup.kind; sh.popClose(); sh.open("settings", k) }
                    }
                }
            }
        }
    }
}
