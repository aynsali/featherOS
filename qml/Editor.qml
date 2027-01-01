// A multi-line box for code and notes.
import QtQuick
import "."

Rectangle {
    id: e
    property alias text: edit.text
    property bool mono: true
    function take() { edit.forceActiveFocus() }
    signal typed()            // the person changed the text, not the program
    radius: 18
    color: mono ? "#05080b" : Theme.s1      // code stays on black; writing follows the theme
    border.color: edit.activeFocus ? Theme.accent : Theme.line
    Flickable {
        id: f
        anchors.fill: parent
        anchors.margins: 14
        clip: true
        contentWidth: width
        contentHeight: edit.height
        boundsBehavior: Flickable.StopAtBounds
        function follow(r) {
            if (contentY > r.y) contentY = r.y
            else if (contentY + height < r.y + r.height) contentY = r.y + r.height - height
        }
        TextEdit {
            id: edit
            onTextChanged: if (activeFocus) e.typed()
            width: f.width
            height: Math.max(implicitHeight, f.height)
            wrapMode: TextEdit.Wrap
            color: e.mono ? "#dff5ea" : Theme.text
            selectionColor: Theme.accent
            selectedTextColor: Theme.accentText
            selectByMouse: true
            persistentSelection: true
            activeFocusOnTab: true
            textFormat: TextEdit.PlainText
            font.family: e.mono ? "Geist Mono" : "Roboto"
            font.pixelSize: 14
            renderType: Text.NativeRendering
            onCursorRectangleChanged: f.follow(cursorRectangle)
            Keys.onTabPressed: insert(cursorPosition, "    ")
        }
    }
}
