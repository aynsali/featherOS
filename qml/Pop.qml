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
    readonly property real full: ({wifi: 260, bt: 260, sound: 260, batt: 250, display: 300, power: 190})[kind] || lastFull
    property real lastFull: 260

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
            popup.lastFull = popup.full
            popup.gliding = wasOut
            popup.open = true
            if (popup.kind !== kind) popup.data_ = undefined
            popup.kind = kind
            popup.anchorY = y
            popup.load(kind)
            shrink.stop()
            grow.to = popup.full
            grow.restart()
            popIn.restart()
            if (!wasOut) Qt.callLater(function () { popup.gliding = true })
        }
    }
    NumberAnimation { id: grow; target: popup; property: "grown"; duration: 450; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring }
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


    readonly property real wanted: content.height + 24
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
        Shadow { x: box.x; y: box.y; width: box.width; height: box.height; r: box.r; opacity: Math.min(1, popup.grown / Math.max(1, popup.full)) }
        Panel {
            id: box
            x: parent.width - width
            y: Math.round(popup.by)
            width: Math.max(0, Math.round(popup.grown))
            height: Math.round(popup.bh)
            tl: !popup.atTop && width > 2 * r
            bl: !popup.atBottom && width > 2 * r
            r: Math.min(22, width / 2)
            clip: true
            Flickable {
                x: box.width - width - 6
                y: 12 + (popup.atTop ? popup.edge : 0)
                width: popup.full - 18
                height: Math.max(0, box.height - 24 - (popup.atTop || popup.atBottom ? popup.edge : 0))
                clip: true
                contentHeight: content.height
                boundsBehavior: Flickable.StopAtBounds
                transform: Translate { id: nudge }
                ParallelAnimation {
                    id: popIn
                    NumberAnimation { target: nudge; property: "x"; from: 10; to: 0; duration: 350; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.ease }
                    NumberAnimation { target: content; property: "opacity"; from: 0; to: 1; duration: 300 }
                }
                Column {
                    id: content
                    width: parent.width
                    spacing: 6
                    Item {
                        visible: popup.kind !== "power"
                        width: parent.width; height: 26
                        Label {
                            x: 6; anchors.verticalCenter: parent.verticalCenter
                            text: ({wifi: "Wi-Fi", bt: "Bluetooth", sound: "Sound", display: "Display", batt: "Battery"})[popup.kind] || ""
                            size: 14.5; font.weight: Font.DemiBold
                        }
                        Row {
                            visible: popup.kind === "wifi"
                            anchors.right: parent.right; anchors.rightMargin: 4; anchors.verticalCenter: parent.verticalCenter
                            spacing: 6
                            Rectangle { anchors.verticalCenter: parent.verticalCenter; width: 7; height: 7; radius: 3.5; color: M.net === "wifi" ? Theme.accent : Theme.text3 }
                            Muted { text: M.net === "wifi" ? "Connected" : M.net === "wired" ? "Using a cable" : "Not connected"; size: 12; wrapMode: Text.NoWrap }
                        }
                    }
                    WifiPanel { id: wifi; visible: popup.kind === "wifi"; width: content.width; onWantsKeys: sh.popKeys() }
                    BtPanel { id: bt; visible: popup.kind === "bt"; width: content.width }
                    LevelSlide { id: level; visible: popup.kind === "sound" || popup.kind === "display"; width: content.width; kind: popup.kind === "display" ? "display" : "sound" }

                    // ---------- display: quick switches, wallpapers and the way to the parent ----------
                    Row {
                        visible: popup.kind === "display"
                        width: parent.width
                        topPadding: 4
                        Repeater {
                            model: [["moon", "Dark"], ["expand", "Full screen"], ["bell", "Quiet"]]
                            Tap {
                                id: qt
                                width: content.width / 3; height: 56; ringRadius: 14
                                readonly property bool on: index === 0 ? S.mode !== "light" : index === 1 ? M.fsUser : M.quiet
                                onClicked: index === 0 ? Theme.act("mode", {mode: S.mode === "light" ? "dark" : "light"}) : index === 1 ? sh.fullscreen() : sh.setQuiet(!M.quiet)
                                Rectangle {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    width: 38; height: 38; radius: qt.on ? 13 : 19
                                    color: qt.on ? Theme.accent : qt.hovered ? Theme.s2 : Theme.s1
                                    Behavior on radius { NumberAnimation { duration: 350; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.fast } }
                                    Behavior on color { ColorAnimation { duration: 250 } }
                                    Gl { anchors.centerIn: parent; size: 17; name: modelData[0]; color: qt.on ? Theme.accentText : Theme.text }
                                }
                                Label { anchors.horizontalCenter: parent.horizontalCenter; y: 42; text: modelData[1]; size: 10; font.weight: Font.DemiBold; color: qt.on ? Theme.text : Theme.text2 }
                            }
                        }
                    }
                    Walls { visible: popup.kind === "display"; width: content.width; tall: 40 }
                    Row {
                        visible: popup.kind === "display"
                        width: parent.width
                        topPadding: 4
                        spacing: 6
                        Repeater {
                            model: [["shield", "Parent", "parent"], ["lock", "Lock", ""], ["sliders", "Settings", "settings"]]
                            Tap {
                                width: (content.width - 12) / 3; height: 34; ringRadius: 17
                                onClicked: { sh.popClose(); modelData[2] === "parent" ? sh.open("parent") : modelData[2] === "settings" ? sh.open("settings", "display") : sh.breakStart() }
                                Rectangle { anchors.fill: parent; radius: 17; color: parent.hovered ? Theme.s2 : Theme.s1 }
                                Row {
                                    anchors.centerIn: parent; spacing: 6
                                    Gl { anchors.verticalCenter: parent.verticalCenter; size: 13; name: modelData[0] }
                                    Label { anchors.verticalCenter: parent.verticalCenter; text: modelData[1]; size: 12; font.weight: Font.DemiBold }
                                }
                            }
                        }
                    }
                    Muted { visible: popup.kind === "display" && S.parent_online === true; x: 6; text: "Your parent has the dashboard open now."; size: 11.5; color: Theme.lesson }

                    ListItem {
                        visible: popup.kind === "batt"
                        width: content.width; enabled: false
                        icon: "batt"; title: M.batt + "%"; sub: M.charging ? "Charging" : "On battery"
                    }

                    PowerList { visible: popup.kind === "power"; width: content.width; onChosen: sh.popClose() }

                    Tap {
                        visible: ["wifi", "bt", "sound"].indexOf(popup.kind) >= 0
                        width: content.width; height: 32; ringRadius: 16
                        onClicked: { var k = popup.kind; sh.popClose(); sh.open("settings", k) }
                        Rectangle { anchors.fill: parent; radius: 16; color: parent.hovered ? Theme.s2 : Theme.s1 }
                        Label { anchors.centerIn: parent; text: popup.kind === "wifi" ? "Wi-Fi settings" : popup.kind === "bt" ? "Bluetooth settings" : "Sound settings"; size: 12; font.weight: Font.DemiBold }
                    }
                }
            }
        }
    }
}
