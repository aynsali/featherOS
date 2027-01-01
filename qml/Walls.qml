import QtQuick
import "."

Row {
    id: walls
    property int tall: 44
    spacing: 8
    Repeater {
        model: ["dusk", "forest", "alpine", "meadow", "dunes"]
        Tap {
            width: (walls.width - 32) / 5; height: walls.tall; ringRadius: 14
            onClicked: Theme.act("wall", {wall: modelData})
            Image { anchors.fill: parent; anchors.margins: 2; source: Theme.img("wall", modelData + "-th", "12"); sourceSize: Qt.size(width, height) }
            Rectangle { anchors.fill: parent; radius: 14; color: "transparent"; border.width: 2; border.color: S.wall === modelData ? Theme.accent : "transparent" }
        }
    }
}
