import QtQuick
import "."

Rectangle {
    property bool glass: false
    color: glass ? Theme.glass : Theme.s1
    border.width: 1
    border.color: Theme.light ? Theme.line : Theme.tint("#ffffff", 0.07)
    radius: 26
}
