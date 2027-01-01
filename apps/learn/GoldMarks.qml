// Two marks under a finished step, filled one by one as it is revised. The count reads without colour.
import QtQuick

Rectangle {
    id: marks
    property int level: 0
    property int dot: 8
    width: dot * 4; height: Math.round(dot * 1.5) + 4; radius: height / 2
    // grey until both revisions are in, so that "done" never looks like gold
    color: level >= 2 ? "#2b2005" : "#26282c"
    border.width: 1; border.color: level >= 2 ? "#e8bc45" : "#6b6f76"
    Row {
        anchors.centerIn: parent; spacing: Math.round(marks.dot * 0.62)
        Repeater {
            model: 2
            Rectangle {
                width: marks.dot - 1; height: width; rotation: 45; radius: 1.5
                antialiasing: true
                color: index < marks.level ? "#ffe27a" : "transparent"
                border.width: index < marks.level ? 0 : 1.5; border.color: "#9aa0a8"
            }
        }
    }
}
