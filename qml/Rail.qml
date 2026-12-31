// The right bar, one with the bezel. Sizes are the approved design's: 60 wide, 40 px pieces, 17 px icons.
import QtQuick
import "."

Rectangle {
    id: rail
    color: Theme.frame
    readonly property int unread: (S.messages || []).filter(function (m) { return !m.read }).length + (S.ready.length ? 1 : 0)

    // resting the pointer on a button opens its pop-up
    Timer {
        id: rest
        interval: 130
        property string kind
        property Item from
        onTriggered: sh.pop(kind, from.mapToItem(rail, 0, from.height / 2).y, true)
    }
    function hover(kind, item) { rest.kind = kind; rest.from = item; rest.restart() }
    function press(kind, item) { rest.stop(); sh.pop(kind, item.mapToItem(rail, 0, item.height / 2).y) }

    Column {
        id: top
        anchors.horizontalCenter: parent.horizontalCenter
        y: 12
        spacing: 8

        Tap {
            width: 40; height: 40; ringRadius: 14
            onClicked: sh.island("alerts")
            Rectangle { anchors.fill: parent; radius: 14; color: parent.hovered ? Theme.s1 : "transparent" }
            Emblem { size: 30; anchors.centerIn: parent }
            Rectangle {
                visible: rail.unread > 0
                x: parent.width - width + 2; y: -1
                width: Math.max(15, n.width + 8); height: 15; radius: 7.5; color: Theme.lesson
                Label { id: n; anchors.centerIn: parent; text: rail.unread; size: 10; font.weight: Font.Bold; color: "#ffffff" }
            }
        }
        Rectangle {
            width: 40; height: pills.height + 8; radius: 20; color: Theme.s1
            Column {
                id: pills
                x: 4; y: 4
                spacing: 2
                Repeater {
                    model: [["wifi", "wifi"], ["bt", "bt"], ["sound", "vol"]].concat(M.batt < 0 ? [] : [["batt", "batt"]]).concat([["display", "sliders"]])
                    Tap {
                        id: st
                        width: 32; height: 34; ringRadius: 16
                        readonly property bool open: M.pop === modelData[0]
                        // Wi-Fi shows whether it is joined to a network; the others are always drawn solid
                        readonly property bool off: modelData[0] === "wifi" && M.net !== "wifi"
                        onClicked: rail.press(modelData[0], this)
                        onEntered: rail.hover(modelData[0], this)
                        onExited: rest.stop()
                        Rectangle { anchors.fill: parent; radius: 16; color: st.open ? Theme.accent : st.hovered ? Theme.s2 : "transparent"; Behavior on color { ColorAnimation { duration: 140 } } }
                        Gl { anchors.centerIn: parent; size: 17; name: modelData[1]; color: st.open ? Theme.accentText : Theme.text; opacity: st.off ? 0.34 : 1 }
                        Item {   // the stroke through a Wi-Fi mark that is not connected
                            visible: st.off
                            anchors.centerIn: parent
                            rotation: -45
                            Rectangle { anchors.centerIn: parent; width: 21; height: 4.5; radius: 2.25; color: st.open ? Theme.accent : st.hovered ? Theme.s2 : Theme.s1 }
                            Rectangle { anchors.centerIn: parent; width: 20; height: 1.7; radius: 0.85; color: st.open ? Theme.accentText : Theme.text }
                        }
                        Rectangle {   // a parent has the dashboard open right now
                            visible: modelData[0] === "display" && S.parent_online === true
                            x: parent.width - 9; y: 6; width: 7; height: 7; radius: 3.5; color: Theme.lesson
                        }
                    }
                }
            }
        }
        Tap {
            id: pw
            width: 40; height: 40; ringRadius: 20
            readonly property bool open: M.pop === "power"
            onClicked: rail.press("power", this)
            onEntered: rail.hover("power", this)
            onExited: rest.stop()
            Rectangle { anchors.fill: parent; radius: 20; color: pw.open ? Theme.accent : pw.hovered ? Theme.s2 : Theme.s1; Behavior on color { ColorAnimation { duration: 140 } } }
            Gl { anchors.centerIn: parent; size: 18; name: "power"; color: pw.open ? Theme.accentText : Theme.text }
        }
    }

    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 12
        spacing: 0
        Label { anchors.horizontalCenter: parent.horizontalCenter; text: Theme.time(M.now).split(":").join("\n"); size: 16; font.weight: Font.DemiBold; horizontalAlignment: Text.AlignHCenter; lineHeight: 0.96 }
        Label { anchors.horizontalCenter: parent.horizontalCenter; topPadding: 2; text: Theme.date(M.now, "ddd"); size: 10; color: Theme.text3 }
        Item { width: 1; height: 10 }
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 44; height: spaceCol.height + 8; radius: 22; color: Theme.s1
            // the pill's leading end moves first and the trailing end catches up
            Rectangle {
                id: spacePill
                property bool down: false
                property int was: 0
                property int at: 0
                property real head: 4 + at * 38
                property real foot: 4 + at * 38 + 52
                readonly property int ws: M.ws
                onWsChanged: { down = ws > was; was = ws; at = ws }
                Component.onCompleted: { was = ws; at = ws }
                Behavior on head { NumberAnimation { duration: spacePill.down ? 620 : 400; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
                Behavior on foot { NumberAnimation { duration: spacePill.down ? 400 : 620; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
                x: 4; y: head
                width: 36; height: Math.max(20, foot - head); radius: 18
                color: Theme.accent
            }
            Column {
                id: spaceCol
                x: 4; y: 4
                spacing: 2
                Repeater {
                    model: Theme.spaces
                    Tap {
                        readonly property bool now: M.ws === index
                        width: 36; height: now ? 52 : 36; ringRadius: 18
                        Behavior on height { NumberAnimation { duration: 400; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
                        onClicked: { rest.stop(); sh.workspace(index) }
                        Rectangle { anchors.fill: parent; radius: 18; color: !parent.now && parent.hovered ? Theme.s2 : "transparent" }
                        Gl { anchors.centerIn: parent; size: 18; name: modelData[0]; color: parent.now ? Theme.accentText : Theme.text2 }
                    }
                }
            }
        }
    }
}
