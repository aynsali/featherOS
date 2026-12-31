// The soft shadow of the design under an open panel. It is what makes its curved joins readable on dark walls.
import QtQuick

Item {
    id: s
    property real r: 24
    Repeater {
        model: 7
        Rectangle {
            x: -(index + 1) * 2
            y: 6 - (index + 1) * 2
            width: s.width + (index + 1) * 4
            height: s.height + (index + 1) * 4
            radius: s.r + (index + 1) * 2
            color: Qt.rgba(0, 0, 0, 0.055)
        }
    }
}
