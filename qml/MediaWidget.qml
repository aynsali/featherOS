// Widget: the song playing, with its controls.
import QtQuick
import "."

Rectangle {
    id: media
    height: 88
    radius: 20
    color: Theme.tonal
    property string song: ""
    Component.onCompleted: { var s = sh.songs(); song = s.length ? s[0] : "" }

    component Key: Tap {
        id: key
        property string icon
        property bool main: false
        width: main ? 44 : 34; height: 44; ringRadius: 22
        Rectangle { anchors.fill: parent; radius: key.main ? (key.pressed ? 12 : 16) : 22; color: key.main ? Theme.accent : key.hovered ? Theme.tint(Theme.tonalText, 0.1) : "transparent" }
        Gl { anchors.centerIn: parent; size: 17; name: key.icon; color: key.main ? Theme.accentText : Theme.tonalText }
    }

    Tap {
        x: 16; anchors.verticalCenter: parent.verticalCenter; width: 56; height: 56; ringRadius: 14
        onClicked: sh.open("music")
        Rectangle { anchors.fill: parent; radius: 14; color: Theme.third; Gl { anchors.centerIn: parent; size: 24; name: "music"; color: Theme.thirdText } }
    }
    Column {
        x: 84; anchors.verticalCenter: parent.verticalCenter
        width: parent.width - x - keys.width - 16
        Label { width: parent.width; text: M.track || media.song || "No songs yet"; size: 14; font.weight: Font.Medium; elide: Text.ElideRight; color: Theme.tonalText }
        Label { width: parent.width; text: M.track ? (M.paused ? "Paused" : "Playing") : media.song ? "Your music" : "Add some to Music"; size: 12; elide: Text.ElideRight; color: Theme.tonalText }
    }
    Row {
        id: keys
        anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter
        Key { icon: "prev"; onClicked: sh.musicStep(-1) }
        Key { icon: M.track && !M.paused ? "pause" : "play"; main: true; onClicked: sh.musicToggle() }
        Key { icon: "next"; onClicked: sh.musicStep(1) }
    }
}
