import QtQuick
import "."

Text {
    property real size: 15
    property real tight: 0
    color: Theme.text
    textFormat: Text.PlainText
    font.family: "Geist"
    font.pixelSize: Math.round(size)
    font.letterSpacing: tight * size
    renderType: Text.NativeRendering
}
