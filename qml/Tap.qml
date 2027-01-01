// Anything that can be pressed: hover, press and keyboard focus.
import QtQuick
import "."

Item {
    id: tap
    property bool hovered: area.containsMouse
    property bool pressed: area.pressed
    signal clicked()
    signal entered()
    signal exited()
    activeFocusOnTab: enabled
    property real dip: area.pressed ? 0.98 : 1
    // down quickly, back with a small spring
    Behavior on dip { NumberAnimation { duration: area.pressed ? 70 : 260; easing.type: area.pressed ? Easing.OutQuad : Easing.OutBack; easing.overshoot: 4 } }
    transform: Scale { origin.x: tap.width / 2; origin.y: tap.height / 2; xScale: tap.dip; yScale: tap.dip }
    Keys.onReturnPressed: clicked()
    Keys.onSpacePressed: clicked()
    property real ringRadius: Math.min(height / 2, 20)
    Rectangle {
        visible: tap.activeFocus
        anchors.fill: parent
        anchors.margins: -2
        radius: tap.ringRadius + 2
        color: "transparent"
        border.color: Theme.accent
        border.width: 2
        z: 10
    }
    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: tap.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: tap.clicked()
        onEntered: tap.entered()
        onExited: tap.exited()
    }
}
