import QtQuick
import "."

Flow {
    width: parent ? parent.width : 0
    spacing: 12
    readonly property int across: Math.max(1, Math.floor((width + 12) / 192))
    readonly property real cell: Math.floor((width - (across - 1) * 12) / across)
}
