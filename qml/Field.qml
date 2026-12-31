import QtQuick
import "."

Rectangle {
    id: f
    property alias text: input.text
    property alias input: input
    property string hint
    property bool secret: false
    property string icon: ""
    signal accepted()
    function take() { input.forceActiveFocus() }
    implicitHeight: 44
    implicitWidth: 220
    radius: 14
    color: Theme.s2
    border.color: input.activeFocus ? Theme.accent : Theme.line
    Gl { visible: !!f.icon; x: 15; anchors.verticalCenter: parent.verticalCenter; size: 17; name: f.icon || "search"; color: Theme.text2 }
    TextInput {
        id: input
        anchors.fill: parent
        anchors.leftMargin: f.icon ? 42 : 14
        anchors.rightMargin: 14
        verticalAlignment: TextInput.AlignVCenter
        color: Theme.text
        selectionColor: Theme.accent
        selectedTextColor: Theme.accentText
        selectByMouse: true
        clip: true
        activeFocusOnTab: true
        echoMode: f.secret ? TextInput.Password : TextInput.Normal
        font.family: "Geist"
        font.pixelSize: 15
        renderType: Text.NativeRendering
        onAccepted: f.accepted()
    }
    Muted {
        visible: !input.text && !input.preeditText
        anchors.verticalCenter: parent.verticalCenter
        x: f.icon ? 42 : 14
        text: f.hint
        wrapMode: Text.NoWrap
        color: Theme.text3
    }
}
