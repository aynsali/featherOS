// One thing to do: a class, a note, a practice set, a checklist or an exam.
import QtQuick
import "."

Tap {
    id: row
    property var st
    property string type: "note"
    property string title
    property string sub
    property string word
    property string state_: ""     // "done", "wait", "back" or "" colours the word
    width: parent ? parent.width : 0
    height: 58
    opacity: enabled ? 1 : 0.45
    ringRadius: 16
    Rectangle { anchors.fill: parent; radius: 16; color: row.st.card }
    Rectangle { anchors.fill: parent; radius: 16; color: Theme.line; visible: row.hovered && row.enabled }
    Rectangle {
        x: 12; anchors.verticalCenter: parent.verticalCenter
        width: 36; height: 36; radius: 11
        color: Theme.tint(Qt.darker(row.st.tone(row.type), 1.0), 0.17)
        Gl { anchors.centerIn: parent; size: 18; name: row.type === "video" ? "play" : row.type === "check" ? "check" : row.type === "practice" ? "target" : row.type === "exam" ? "star" : "doc"; color: row.st.tone(row.type) }
    }
    Column {
        x: 60
        width: row.width - x - end.width - 26
        anchors.verticalCenter: parent.verticalCenter
        Label { width: parent.width; text: row.title; size: 14; font.weight: Font.DemiBold; elide: Text.ElideRight }
        Muted { width: parent.width; text: row.sub; size: 12; elide: Text.ElideRight; wrapMode: Text.NoWrap }
    }
    Label {
        id: end
        anchors.right: parent.right; anchors.rightMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        text: row.word; size: 12; font.weight: Font.DemiBold
        color: row.state_ === "done" ? row.st.good : row.state_ === "wait" ? row.st.wait : row.state_ === "back" ? Theme.lesson : row.st.accent
    }
}
