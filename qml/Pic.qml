// One of Feather's own pictures from ui/pics (made by tools/make_pics.py), read by the art painter.
import QtQuick

Image {
    property string name
    property real size: 48
    width: size; height: size
    fillMode: Image.PreserveAspectFit
    sourceSize: Qt.size(Math.round(width), Math.round(height))
    source: name && width > 0 ? "image://art/pic/" + name : ""
}
