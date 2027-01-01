// One piece of the home screen: the learning surface, a soft edge, and one thing to press.
import QtQuick
import "."

Rectangle {
    id: piece
    property string says: ""
    property bool press: true
    signal clicked()
    default property alias body: inside.data
    radius: Reward.shape.hero
    color: Reward.surface.card
    border.width: 1; border.color: Theme.tint(Reward.surface.line, 0.8)
    Tap { anchors.fill: parent; ringRadius: piece.radius; visible: piece.press; Accessible.name: piece.says; onClicked: piece.clicked() }
    Item { id: inside; anchors.fill: parent }
}
