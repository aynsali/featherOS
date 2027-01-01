// One piece of the home screen: the wallpaper's own tone, no edge, one corner shape. `at` is where it stands on its
// board, in the board's own units; `u` is how much the board is grown on this screen, and every size inside uses it.
import QtQuick
import "."

Rectangle {
    id: piece
    property var at: [0, 0, 100, 100]
    property string says: ""
    property bool press: true
    signal clicked()
    default property alias body: inside.data
    property color fill: Theme.wCard
    readonly property var board: parent
    readonly property real u: board && board.u ? board.u : 1
    x: board && board.left0 !== undefined ? board.left0 + Math.round(at[0] * u) : 0
    y: board && board.top0 !== undefined ? board.top0 + Math.round(at[1] * u) : 0
    width: Math.round(at[2] * u); height: Math.round(at[3] * u)
    radius: Math.round(28 * u)
    color: Theme.frosted ? "transparent" : fill
    Image {   // glass: the part of the wallpaper behind this piece, cut from one blurred copy of it
        anchors.fill: parent
        visible: Theme.frosted
        source: visible && piece.board && width > 0 && height > 0
                ? Theme.img("frost", S.wall, [piece.x, piece.y, Math.round(piece.board.width), Math.round(piece.board.height + (M.fsUser ? 0 : 52)), piece.radius, Theme.light ? "daylight" : "shade"].join(",")) : ""
        sourceSize: Qt.size(width, height)
    }
    Rectangle { anchors.fill: parent; visible: Theme.frosted; radius: piece.radius; color: piece.fill }
    Tap { anchors.fill: parent; ringRadius: piece.radius; visible: piece.press; Accessible.name: piece.says; onClicked: piece.clicked() }
    Item { id: inside; anchors.fill: parent }
}
