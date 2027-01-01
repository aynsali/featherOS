// The raised button of learning, games and Feather: it stands on a darker edge and goes down when pressed.
// With "done" set it shows a tick that draws itself, with a small burst.
import QtQuick
import "."

Tap {
    id: gb
    property string meaning: "done"     // done (green), coin (gold), xp (blue)
    property string label: "Done"
    property string icon: ""
    property bool done: false
    property bool held: false           // for pictures of the pressed state
    property var paint: null
    property real words: 16             // the size of the label; the icon follows it
    readonly property var c: paint || Reward.of(meaning)
    readonly property bool down: pressed || held || done
    readonly property color ink: enabled ? c.onFill : Reward.surface.text2
    implicitHeight: 54; implicitWidth: Math.max(120, row.implicitWidth + 52)
    width: implicitWidth; height: implicitHeight
    ringRadius: 18; dip: 1
    Accessible.role: Accessible.Button
    Accessible.name: label

    Rectangle { y: 6; width: parent.width; height: parent.height - 6; radius: 18; color: gb.enabled ? Qt.darker(gb.c.fill, 1.55) : Reward.surface.line }
    Rectangle {
        id: face
        y: gb.down ? 4 : 0
        width: parent.width; height: parent.height - 6; radius: 18
        color: !gb.enabled ? Reward.surface.raised : gb.hovered && !gb.down ? Qt.lighter(gb.c.fill, 1.08) : gb.c.fill
        Behavior on y { NumberAnimation { duration: 80 } }
        Rectangle { x: 16; y: 3; width: parent.width - 32; height: 2; radius: 1; color: "#ffffff"; opacity: gb.enabled ? 0.45 : 0.08 }   // a thin light along the top edge
        Row {
            id: row
            anchors.centerIn: parent; spacing: 9
            Gl { visible: gb.icon !== "" && !gb.done; anchors.verticalCenter: parent.verticalCenter; size: Math.round(gb.words * 1.19); name: gb.icon || "check"; color: gb.ink }
            Canvas {
                id: tick
                visible: gb.done; width: 24; height: 20; anchors.verticalCenter: parent.verticalCenter
                property real t: gb.done ? 1 : 0
                Behavior on t { enabled: !Reward.calm; NumberAnimation { duration: 320; easing.type: Easing.OutCubic } }
                onTChanged: requestPaint()
                onVisibleChanged: requestPaint()
                onPaint: {
                    var g = getContext("2d"), a = Math.min(1, t * 2.4), b = Math.max(0, (t - 0.42) / 0.58)
                    g.reset(); g.lineWidth = 4.5; g.lineCap = "round"; g.lineJoin = "round"; g.strokeStyle = gb.ink
                    if (t <= 0) return
                    g.beginPath(); g.moveTo(3, 11); g.lineTo(3 + 6 * a, 11 + 6 * a)
                    if (b > 0) g.lineTo(9 + 12 * b, 17 - 14 * b)
                    g.stroke()
                }
            }
            Label { anchors.verticalCenter: parent.verticalCenter; text: gb.label; size: gb.words; font.weight: Font.Bold; color: gb.ink }
        }
    }
    // the burst when it is done
    Repeater {
        model: 10
        Rectangle {
            required property int index
            property real out: 0
            readonly property real a: index * Math.PI / 5 + 0.3
            visible: out > 0 && out < 1
            width: index % 2 ? 6 : 9; height: width; radius: width / 2
            color: index % 3 ? gb.c.bar : "#ffffff"
            x: gb.width / 2 - width / 2 + Math.cos(a) * (gb.width / 2 + 4) * (0.5 + out * 0.75)
            y: gb.height / 2 - height / 2 + Math.sin(a) * (gb.height / 2 + 4) * (0.4 + out * 1.25)
            opacity: 1 - out
            NumberAnimation on out { id: fly; running: false; from: 0.01; to: 1; duration: 520; easing.type: Easing.OutCubic }
            Connections { target: gb; function onDoneChanged() { if (gb.done && !Reward.calm) fly.restart() } }
        }
    }
}
