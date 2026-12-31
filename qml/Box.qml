// A block inside the island or a pop-up: raised surface, 18 px corners.
import QtQuick
import "."

Rectangle {
    default property alias items: inner.data
    property alias title: head.text
    color: Theme.s1
    radius: 18
    Label { id: head; visible: !!text; x: 14; y: 12; size: 12.5; font.weight: Font.DemiBold; color: Theme.text2 }
    Item { id: inner; x: 14; y: head.visible ? 36 : 12; width: parent.width - 28; height: parent.height - y - 12 }
}
