// One rounded screen corner in full screen mode: the frame colour outside the curve, so it stays rounded over app windows too.
import QtQuick
import "."

Item {
    id: corner
    property int at: 0             // 0 top left, 1 top right, 2 bottom left, 3 bottom right
    function openArg(a) { at = Number(a) }
    clip: true
    readonly property real cx: at % 2 ? 0 : width    // the centre of the curve
    readonly property real cy: at > 1 ? 0 : height
    Rectangle { x: corner.cx - 60; y: corner.cy - 60; width: 120; height: 120; radius: 60; color: "transparent"; border.width: 30; border.color: Theme.frame }
    Rectangle { x: corner.cx - 31; y: corner.cy - 31; width: 62; height: 62; radius: 31; color: "transparent"; border.width: 2; border.color: Theme.light ? Qt.rgba(0.04, 0.12, 0.08, 0.34) : Qt.rgba(1, 1, 1, 0.3) }
}
