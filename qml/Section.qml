// A rounded card of rows, with an optional title above it.
import QtQuick
import "."

Column {
    id: sec
    property string title
    default property alias rows: col.data
    property color fill: Theme.s3
    spacing: 8
    Label { visible: sec.title !== ""; x: 6; text: sec.title; size: 13; font.weight: Font.Medium; color: Theme.accent }
    Rectangle {
        width: sec.width
        height: col.height
        radius: 20
        color: sec.fill
        Column { id: col; width: parent.width }
    }
}
