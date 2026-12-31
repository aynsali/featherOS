import QtQuick
import "."

Text {
    property int size: 15
    property real tight: 0
    color: Theme.text
    textFormat: Text.PlainText
    font.family: "Geist"
    font.pixelSize: size
    font.letterSpacing: tight * size
    renderType: Text.NativeRendering
}
