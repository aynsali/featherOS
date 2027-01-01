// The child's profile card: the chosen background, portrait and frame, with level and rank.
import QtQuick
import "."

Item {
    id: pc
    property string card: "dawn"
    property string avatar: "robin"
    property string frame: "plain"
    property string name: ""
    property int level: 1
    property string rank: ""
    property int art: 0
    property string league: ""
    property real value: -1      // XP toward the next level; hidden when below zero
    property string toNext: ""   // says what the bar counts
    property int corner: 24
    implicitHeight: 148
    Image {
        anchors.fill: parent
        source: width > 0 ? Theme.img("card", pc.card, "" + pc.corner) : ""
        sourceSize: Qt.size(width, height)
    }
    Rectangle { anchors.fill: parent; radius: pc.corner; color: "#000000"; opacity: 0.22 }
    Image {
        id: face
        x: 14; anchors.verticalCenter: parent.verticalCenter
        width: Math.min(pc.width < 340 ? 84 : 104, pc.height - 32); height: width
        source: Theme.img("avatar", pc.avatar, pc.frame); sourceSize: Qt.size(width, height)
    }
    Column {
        x: face.x + face.width + 14; anchors.verticalCenter: parent.verticalCenter
        width: parent.width - x - 14
        spacing: 3
        Label { width: parent.width; text: pc.name; size: 21; color: "#ffffff"; font.weight: Font.Bold; elide: Text.ElideRight; visible: text !== "" }
        Row {
            spacing: 6
            Image { width: 26; height: 26; source: Theme.img("rankmedal", "" + pc.art); sourceSize: Qt.size(26, 26) }
            Label { anchors.verticalCenter: parent.verticalCenter; width: Math.min(implicitWidth, parent.parent.width - 32); elide: Text.ElideRight; wrapMode: Text.NoWrap; text: "Level " + pc.level + " · " + pc.rank; size: pc.width < 340 ? 12 : 14; color: "#ffffff"; font.weight: Font.DemiBold }
        }
        Rectangle {
            visible: pc.value >= 0
            width: Math.min(220, parent.width); height: 8; radius: 4; color: "#50000000"
            Rectangle { width: parent.width * Math.max(0.03, Math.min(1, pc.value)); height: 8; radius: 4; color: "#ffffff" }
        }
        Label { visible: pc.value >= 0 && pc.toNext !== ""; width: parent.width; text: pc.toNext; size: 11; color: "#e8ecff"; elide: Text.ElideRight; wrapMode: Text.NoWrap }
        Label { visible: pc.league !== ""; text: pc.league + " league"; size: 12; color: "#e8ecff"; topPadding: pc.value >= 0 ? 4 : 0 }
    }
}
