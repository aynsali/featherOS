import QtQuick
import "."

Tap {
    id: b
    property string label
    property bool ghost: false
    property bool small: false
    implicitHeight: small ? 34 : 44
    implicitWidth: t.implicitWidth + (small ? 28 : 40)
    ringRadius: height / 2
    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: !b.enabled ? Theme.s2 : b.ghost ? (b.hovered ? Qt.lighter(Theme.s2, 1.15) : Theme.s2) : (b.hovered ? Qt.lighter(Theme.accent, 1.07) : Theme.accent)
        Behavior on color { ColorAnimation { duration: 200 } }
    }
    Label {
        id: t
        anchors.centerIn: parent
        text: b.label
        size: b.small ? 13 : 15
        font.weight: Font.Bold
        color: !b.enabled ? Theme.text3 : b.ghost ? Theme.text : Theme.accentText
    }
}
