// The child's own songs from the Music folder, with the one playing beside them.
import QtQuick
import "."

Item {
    id: music
    implicitHeight: 196
    property var songs: []
    function load() { songs = sh.songs() }
    component Cover: Rectangle {
        property int n: 0
        radius: width * 0.2
        color: [Theme.third, Theme.tonal, Theme.accentBox][n % 3]
        Gl { anchors.centerIn: parent; size: parent.width * 0.4; name: "music"; color: [Theme.thirdText, Theme.tonalText, Theme.accentBoxText][parent.n % 3] }
    }
    component Round: Tap {
        property string icon
        property bool main: false
        width: main ? 42 : 32; height: width; ringRadius: width / 2
        Rectangle { anchors.fill: parent; radius: width / 2; color: parent.main ? Theme.accent : parent.hovered ? Theme.line : "transparent" }
        Gl { anchors.centerIn: parent; size: parent.main ? 16 : 14; name: parent.icon; color: parent.main ? Theme.accentText : Theme.text }
    }

    Box {
        width: 240; height: parent.height
        Cover { anchors.horizontalCenter: parent.horizontalCenter; width: 160; height: 160; n: Math.max(0, M.trackAt) }
        Label { y: 176; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: M.track || "Nothing playing"; size: 13; font.weight: Font.DemiBold; elide: Text.ElideRight }
        Muted { y: 196; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: M.track ? "Your music" : "Pick a song"; size: 11.5 }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: -4
            spacing: 6
            Round { icon: "prev"; anchors.verticalCenter: parent.verticalCenter; onClicked: sh.musicStep(-1) }
            Round { icon: M.track && !M.paused ? "pause" : "play"; main: true; onClicked: sh.musicToggle() }
            Round { icon: "next"; anchors.verticalCenter: parent.verticalCenter; onClicked: sh.musicStep(1) }
        }
    }
    Box {
        x: 252; width: parent.width - 252; height: parent.height
        ListView {
            anchors.fill: parent
            anchors.margins: -4
            clip: true
            model: music.songs
            boundsBehavior: Flickable.StopAtBounds
            spacing: 2
            delegate: Tap {
                width: ListView.view.width; height: 40; ringRadius: 12
                onClicked: sh.musicPlay(index)
                Rectangle { anchors.fill: parent; radius: 12; color: parent.hovered ? Theme.line : "transparent" }
                Cover { x: 4; y: 5; width: 30; height: 30; n: index }
                Label { x: 44; width: parent.width - 54; anchors.verticalCenter: parent.verticalCenter; text: modelData; size: 12.5; font.weight: Font.DemiBold; elide: Text.ElideRight; color: M.trackAt === index ? Theme.accent : Theme.text }
            }
        }
        Muted { visible: music.songs.length === 0; anchors.centerIn: parent; width: parent.width - 20; horizontalAlignment: Text.AlignHCenter; text: "Put songs in your Music folder and they show up here." }
    }
}
