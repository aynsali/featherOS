// Something arriving: it fades in while rising into place. Call go() to play it again.
import QtQuick
import "."

SequentialAnimation {
    id: enter
    property Item item
    property Translate shift: Translate {}
    property real rise: 8
    property real from: 1
    property int delay: 0
    property int time: 220
    function go() { stop(); item.opacity = 0; shift.y = Math.min(rise, 10); item.scale = 1; start() }
    Component.onCompleted: { item.transform = [shift]; go() }
    PauseAnimation { duration: Math.min(enter.delay, 60) }
    ParallelAnimation {
        NumberAnimation { target: enter.item; property: "opacity"; to: 1; duration: 160; easing.type: Easing.OutCubic }
        NumberAnimation { target: enter.shift; property: "y"; to: 0; duration: Math.min(enter.time, 260); easing.type: Easing.OutCubic }
    }
}
