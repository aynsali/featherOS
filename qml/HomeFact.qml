// One line of today: a picture, a number in words and what it means. It opens its own page.
import QtQuick
import "."

Tap {
    id: hf
    property real u: 1
    property string head: ""
    property string line: ""
    property color headInk: Theme.wText
    property int pad: Math.round(14 * u)
    default property alias picture: pic.data
    readonly property alias box: pic
    ringRadius: Math.round(20 * u)
    Accessible.name: head + ", " + line
    Item { id: pic; x: hf.pad; anchors.verticalCenter: parent.verticalCenter; width: Math.round(48 * hf.u); height: width }
    Column {
        x: pic.x + pic.width + Math.round(14 * hf.u); anchors.verticalCenter: parent.verticalCenter; width: parent.width - x - Math.round(8 * hf.u); spacing: Math.round(1 * hf.u)
        Label { width: parent.width; text: hf.head; size: 19 * hf.u; font.weight: Font.Bold; color: hf.headInk; elide: Text.ElideRight; wrapMode: Text.NoWrap }
        Label { width: parent.width; text: hf.line; size: 13 * hf.u; color: Theme.wText2; elide: Text.ElideRight; wrapMode: Text.WordWrap; maximumLineCount: 2; lineHeight: 0.95 }
    }
}
