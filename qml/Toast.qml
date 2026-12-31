// A short notice above the shelf. It goes by itself; a press opens the list.
import QtQuick
import "."

Rectangle {
    id: toast
    color: Theme.s2
    radius: 16
    border.width: 1
    border.color: Theme.line
    function fit() { sh.panelSize("toast", Math.max(64, words.implicitHeight + 28)) }
    Component.onCompleted: fit()
    Rectangle { x: 14; anchors.verticalCenter: parent.verticalCenter; width: 36; height: 36; radius: 18; color: Theme.tonal; Gl { anchors.centerIn: parent; size: 17; name: "bell"; color: Theme.tonalText } }
    Label { id: words; x: 62; width: parent.width - 76; anchors.verticalCenter: parent.verticalCenter; text: M.toast; size: 13; wrapMode: Text.Wrap; maximumLineCount: 3; elide: Text.ElideRight; onImplicitHeightChanged: toast.fit() }
    MouseArea { anchors.fill: parent; onClicked: sh.panel("calendar") }
}
