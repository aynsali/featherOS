import QtQuick
import "."

Rectangle {
    property bool glass: false
    color: glass ? Theme.glass : Theme.s1
    border.width: Theme.light ? 1 : 0
    border.color: Theme.line
    radius: 20
}
