import QtQuick
import "."

Rectangle {
    property bool glass: false
    color: glass ? Theme.glass : Theme.s1
    border.color: Theme.line
    radius: 26
}
