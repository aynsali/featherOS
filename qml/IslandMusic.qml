// The child's own songs, from the Music folder.
import QtQuick
import "."

Item {
    id: music
    implicitHeight: 196
    property var songs: []
    function load() { songs = sh.songs() }
    readonly property var covers: [["#ff9a5a", "#d9407a"], ["#2bb8c0", "#2356c9"], ["#8fa8ff", "#5a4fd0"], ["#ffc14d", "#e0641f"]]

    component Cover: Rectangle {
        property int n: 0
        radius: width * 0.24
        gradient: Gradient {
            orientation: Gradient.Vertical
            GradientStop { position: 0; color: music.covers[n % 4][0] }
            GradientStop { position: 1; color: music.covers[n % 4][1] }
        }
        Gl { anchors.centerIn: parent; size: parent.width * 0.42; name: "music"; color: "#ffffff" }
    }
    component Round: Tap {
        property string icon
        property bool main: false
        width: main ? 42 : 32; height: width; ringRadius: width / 2
        Rectangle { anchors.fill: parent; radius: width / 2; color: parent.main ? Theme.text : parent.hovered ? Theme.line : "transparent" }
        Gl { anchors.centerIn: parent; size: parent.main ? 16 : 14; name: parent.icon; color: parent.main ? Theme.frame : Theme.text }
    }

    Box {
        width: 210; height: parent.height
        Cover { anchors.horizontalCenter: parent.horizontalCenter; width: 72; height: 72; n: Math.max(0, M.trackAt) }
        Label { y: 80; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: M.track || "Nothing playing"; size: 13; font.weight: Font.DemiBold; elide: Text.ElideRight }
        Muted { y: 98; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: M.track ? "Your music" : "Pick a song"; size: 11.5 }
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
        x: 220; width: parent.width - 220; height: parent.height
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
