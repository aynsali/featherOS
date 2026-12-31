import QtQuick
import "."

Tap {
    id: b
    property var st
    property string label
    property bool quiet: false
    property bool small: false
    implicitHeight: small ? 34 : 42
    implicitWidth: t.implicitWidth + (small ? 28 : 40)
    ringRadius: height / 2
    opacity: enabled ? 1 : 0.45
    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: b.quiet ? (b.hovered ? Theme.line2 : Theme.line) : b.hovered ? Qt.lighter(b.st.accent, 1.07) : b.st.accent
    }
    Label { id: t; anchors.centerIn: parent; text: b.label; size: b.small ? 13 : 14; font.weight: Font.DemiBold; color: b.quiet ? Theme.text : b.st.ink }
}
