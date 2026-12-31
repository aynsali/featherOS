import QtQuick
import "."

Rectangle {
    property real value: 0
    property color fill: Theme.accent
    property int slide: 500
    implicitHeight: 6
    radius: 3
    color: Theme.line2
    Rectangle {
        height: parent.height
        width: parent.width * Math.max(0, Math.min(1, parent.value))
        radius: 3
        color: parent.fill
        visible: width > 0
        Behavior on width { NumberAnimation { duration: parent ? slide : 0; easing.type: Easing.InOutQuad } }
    }
}
