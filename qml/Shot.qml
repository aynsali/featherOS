// The screenshot bar over a picture of the screen: the whole screen, one window, or an area drawn with the pointer.
import QtQuick
import "."

Item {
    id: shot
    property string mode: "full"   // "window", "area"
    property rect area: Qt.rect(0, 0, 0, 0)
    readonly property bool hasWindow: M.shotWin.width > 4
    readonly property rect pick: mode === "window" ? M.shotWin : mode === "area" ? area : Qt.rect(0, 0, width, height)
    readonly property bool ready: pick.width > 3 && pick.height > 3
    focus: true
    function take() { if (ready) sh.shotSave(Math.round(pick.x), Math.round(pick.y), Math.round(pick.width), Math.round(pick.height)) }
    Keys.onReturnPressed: take()
    Keys.onEnterPressed: take()

    Image { anchors.fill: parent; source: "image://shot/" + M.shot; cache: false }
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
    Rectangle { visible: shot.ready; x: shot.pick.x; y: shot.pick.y; width: shot.pick.width; height: shot.pick.height; color: "transparent"; border.width: 2; border.color: "#ffffff" }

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

    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height - height - 72
        width: tools.width + 16; height: 56; radius: 28
        color: Theme.s1
        border.width: 1; border.color: Theme.line
        MouseArea { anchors.fill: parent }
        Row {
            id: tools
            x: 8; anchors.verticalCenter: parent.verticalCenter
            spacing: 8
            Tap {
                width: 40; height: 40
                onClicked: sh.shotCancel()
                Rectangle { anchors.fill: parent; radius: 20; color: parent.hovered ? Theme.s3 : Theme.s2 }
                Gl { anchors.centerIn: parent; size: 17; name: "close" }
            }
            Rectangle {
                width: seg.width + 8; height: 40; radius: 20; color: Theme.s2
                Row {
                    id: seg
                    x: 4; anchors.verticalCenter: parent.verticalCenter
                    Repeater {
                        model: [["full", "screen", "Full screen"], ["window", "window", "Window"], ["area", "crop", "Area"]]
                        Tap {
                            width: row.width + 24; height: 32; ringRadius: 16
                            enabled: modelData[0] !== "window" || shot.hasWindow
                            opacity: enabled ? 1 : 0.4
                            onClicked: shot.mode = modelData[0]
                            Rectangle { anchors.fill: parent; radius: 16; color: shot.mode === modelData[0] ? Theme.tonal : parent.hovered ? Theme.s3 : "transparent" }
                            Row {
                                id: row; anchors.centerIn: parent; spacing: 6
                                Gl { anchors.verticalCenter: parent.verticalCenter; size: 15; name: modelData[1]; color: shot.mode === modelData[0] ? Theme.tonalText : Theme.text }
                                Label { anchors.verticalCenter: parent.verticalCenter; text: modelData[2]; size: 13; color: shot.mode === modelData[0] ? Theme.tonalText : Theme.text }
                            }
                        }
                    }
                }
            }
            Cta { label: "Capture"; icon: "camera"; enabled: shot.ready; onClicked: shot.take() }
        }
    }
}
