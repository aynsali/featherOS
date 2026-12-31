import QtQuick
import "."

Image {
    property int size: 20
    width: size
    height: size
    sourceSize: Qt.size(size, size)
    smooth: true
    asynchronous: false
}
