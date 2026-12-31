// An inset grouped list: one rounded block of rows with hairlines between them.
import QtQuick
import "."

Rectangle {
    default property alias rows: col.data
    property color fill: Theme.light ? Theme.s1 : Theme.s2
    implicitHeight: col.height
    radius: 14
    color: fill
    border.color: Theme.line
    Column { id: col; width: parent.width }
}
