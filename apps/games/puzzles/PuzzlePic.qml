// One of this app's own pictures, read at the size it is shown.
import QtQuick

Image {
    property string name
    property real size: 24
    width: size; height: size
    sourceSize: Qt.size(Math.ceil(width), Math.ceil(height))
    source: name ? "art/" + name + ".png" : ""
    smooth: true
    asynchronous: false
}
