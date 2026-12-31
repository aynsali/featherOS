// A notice that sits above everything, a full screen game included. It takes no clicks and no keys.
import QtQuick

Rectangle {
    color: "#0c1612"
    radius: 20
    border.color: "#2a3b34"
    Rectangle {
        x: 16; anchors.verticalCenter: parent.verticalCenter
        width: 40; height: 40; radius: 20; color: "#4be3a0"
        Rectangle { x: 18; y: 10; width: 4; height: 13; radius: 2; color: "#04180f" }
        Rectangle { x: 18; y: 27; width: 4; height: 4; radius: 2; color: "#04180f" }
    }
    Column {
        x: 70; anchors.verticalCenter: parent.verticalCenter
        width: parent.width - 86
        spacing: 3
        Text { width: parent.width; text: warnTitle; color: "#f2f7f5"; font.family: "Roboto"; font.pixelSize: 17; font.weight: Font.DemiBold; elide: Text.ElideRight; textFormat: Text.PlainText }
        Text { width: parent.width; text: warnText; color: "#a9bbb3"; font.family: "Roboto"; font.pixelSize: 13; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight; textFormat: Text.PlainText }
    }
}
