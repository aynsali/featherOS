import QtQuick
import "."

Rectangle {
    property alias text: t.text
    radius: 18
    color: "#05080b"
    implicitHeight: t.implicitHeight + 28
    Label {
        id: t
        x: 16
        y: 14
        width: parent.width - 32
        wrapMode: Text.Wrap
        color: "#dff5ea"
        font.family: "Geist Mono"
        size: 14
        lineHeight: 1.25
    }
}
