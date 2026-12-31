// An inset grouped list: one rounded block of rows with hairlines between them.
import QtQuick
import "."

Rectangle {
    default property alias rows: col.data
    property color fill: Theme.light ? Theme.s1 : Theme.s2
    implicitHeight: col.height
    property bool bare: false   // a navigation list: no block behind it
    radius: 20
    color: bare ? "transparent" : fill
    border.color: bare ? "transparent" : Theme.line
    Column { id: col; width: parent.width }
}
