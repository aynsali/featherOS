import QtQuick
import "."

Text {
    property real size: 15
    property real tight: 0
    color: Theme.text
    textFormat: Text.PlainText
    // Bangla words are set in the Bangla face that ships with Feather
    font.family: /[\u0980-\u09ff]/.test(text) ? "Noto Sans Bengali" : "Roboto"
    font.pixelSize: Math.round(size)
    font.letterSpacing: tight * size
    renderType: Text.NativeRendering
}
