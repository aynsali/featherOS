import QtQuick
import "."

Flickable {
    id: f
    default property alias items: col.data
    property alias spacing: col.spacing
    clip: true
    contentWidth: width
    contentHeight: col.height
    boundsBehavior: Flickable.StopAtBounds
    Column {
        id: col
        width: f.width - (f.contentHeight > f.height ? 14 : 0)
        spacing: 10
    }
    Rectangle {
        parent: f
        visible: f.contentHeight > f.height + 1
        anchors.right: parent.right
        width: 8
        radius: 4
        color: Theme.line2
        y: f.visibleArea.yPosition * f.height
        height: f.visibleArea.heightRatio * f.height
    }
}
