import QtQuick
import QtQuick.Layouts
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

    ColumnLayout {
        anchors.fill: parent
        anchors.topMargin: 8
        anchors.bottomMargin: 12
        spacing: 0

        Tap {
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: 42; implicitHeight: 42; ringRadius: 14
            onClicked: sh.island("alerts")
            Rectangle { anchors.fill: parent; radius: 14; color: parent.hovered ? Theme.s1 : "transparent" }
            Emblem { size: 32; anchors.centerIn: parent }
            Rectangle {
                visible: rail.unread > 0
                anchors.right: parent.right
                width: Math.max(15, n.width + 6); height: 15; radius: 8; color: Theme.lesson
                Label { id: n; anchors.centerIn: parent; text: rail.unread; size: 10; font.weight: Font.Bold }
            }
        }
        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 8
            implicitWidth: 42; implicitHeight: pills.height + 8; radius: 21; color: Theme.s1
            Column {
                id: pills
                x: 4; y: 4
                spacing: 2
                Repeater {
                    model: [["wifi", "wifi"], ["bt", "bt"], ["sound", "vol"]].concat(M.batt < 0 ? [] : [["batt", "batt"]]).concat([["display", "sliders"]])
                    Tap {
                        width: 34; height: 34
                        onClicked: rail.press(modelData[0], this)
                        onEntered: rail.hover(modelData[0], this)
                        onExited: rest.stop()
                        Rectangle { anchors.fill: parent; radius: 17; color: M.pop === modelData[0] ? Theme.accent : parent.hovered ? Theme.s2 : "transparent"; Behavior on color { ColorAnimation { duration: 120 } } }
                        Gl { anchors.centerIn: parent; size: 17; name: modelData[1]; color: M.pop === modelData[0] ? Theme.accentText : Theme.text }
                    }
                }
            }
        }
        Repeater {
            model: [["power", "power"], ["parent", "shield"]]
            Tap {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 8
                implicitWidth: 42; implicitHeight: 42
                readonly property bool open: M.pop === modelData[0]
                readonly property bool live: modelData[0] === "parent" && S.parent_online === true
                onClicked: rail.press(modelData[0], this)
                onEntered: rail.hover(modelData[0], this)
                onExited: rest.stop()
                Rectangle { anchors.fill: parent; radius: 21; color: parent.open ? Theme.accent : Theme.s1; border.color: Theme.lesson; border.width: parent.live ? 2 : 0 }
                Gl { anchors.centerIn: parent; name: modelData[1]; color: parent.open ? Theme.accentText : parent.live ? Theme.lesson : Theme.text }
            }
        }
        Item { Layout.fillHeight: true }
        Column {
            Layout.alignment: Qt.AlignHCenter
            Layout.bottomMargin: 10
            Label { anchors.horizontalCenter: parent.horizontalCenter; text: Theme.time(M.now).split(":").join("\n"); size: 16; font.weight: Font.DemiBold; horizontalAlignment: Text.AlignHCenter; lineHeight: 0.92 }
            Muted { anchors.horizontalCenter: parent.horizontalCenter; text: Theme.date(M.now, "d MMM"); size: 10; color: Theme.text3 }
        }
        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: 42; implicitHeight: spaceCol.height + 8; radius: 22; color: Theme.s1
            HoverHandler {
                onHoveredChanged: hovered ? rail.hover("spaces", parent) : rest.stop()
            }
            // its leading end moves first and the trailing end catches up
            Rectangle {
                id: spacePill
                property bool down: false
                property int was: 0
                property real head: 4 + at * 38
                property real foot: 4 + at * 38 + 50
                x: 4
                y: head
                width: 34
                height: Math.max(20, foot - head)
                radius: 17
                color: Theme.accent
                // head and foot read these after the direction is set
                readonly property int ws: M.ws
                property int at: 0
                onWsChanged: { down = ws > was; was = ws; at = ws }
                Component.onCompleted: { was = ws; at = ws }
                Behavior on head { NumberAnimation { duration: spacePill.down ? 620 : 400; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
                Behavior on foot { NumberAnimation { duration: spacePill.down ? 400 : 620; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
            }
            Column {
                id: spaceCol
                x: 4; y: 4
                spacing: 2
                Repeater {
                    model: Theme.spaces
                    Tap {
                        readonly property bool now: M.ws === index
                        width: 34; height: now ? 50 : 36
                        Behavior on height { NumberAnimation { duration: 350; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
                        onClicked: { rest.stop(); sh.workspace(index) }
                        Rectangle { anchors.fill: parent; radius: 17; color: !parent.now && parent.hovered ? Theme.s2 : "transparent" }
                        Gl { anchors.centerIn: parent; name: modelData[0]; color: parent.now ? Theme.accentText : Theme.text2 }
                    }
                }
            }
        }
    }
}
