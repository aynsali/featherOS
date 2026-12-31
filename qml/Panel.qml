// A rectangle whose four corners can each be rounded or square.
import QtQuick
import "."

Item {
    id: p
    property real r: 24
    property bool tl: false
    property bool tr: false
    property bool br: false
    property bool bl: false
    property color color: Theme.frame
    Rectangle { anchors.fill: parent; radius: p.r; color: p.color; antialiasing: true }
    Rectangle { visible: !p.tl; width: p.r; height: p.r; color: p.color }
    Rectangle { visible: !p.tr; width: p.r; height: p.r; x: p.width - width; color: p.color }
    Rectangle { visible: !p.bl; width: p.r; height: p.r; y: p.height - height; color: p.color }
    Rectangle { visible: !p.br; width: p.r; height: p.r; x: p.width - width; y: p.height - height; color: p.color }
}
