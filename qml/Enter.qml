// Something arriving: it fades in while rising into place. Call go() to play it again.
import QtQuick
import "."

SequentialAnimation {
    id: enter
    property Item item
    property Translate shift: Translate {}
    property real rise: 26
    property real from: 0.96
    property int delay: 0
    property int time: 700
    function go() { stop(); item.opacity = 0; shift.y = rise; item.scale = from; start() }
    Component.onCompleted: { item.transform = [shift]; go() }
    PauseAnimation { duration: enter.delay }
    ParallelAnimation {
        NumberAnimation { target: enter.item; property: "opacity"; to: 1; duration: 320; easing.type: Easing.OutCubic }
        NumberAnimation { target: enter.shift; property: "y"; to: 0; duration: enter.time; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring }
        NumberAnimation { target: enter.item; property: "scale"; to: 1; duration: enter.time; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring }
    }
}
