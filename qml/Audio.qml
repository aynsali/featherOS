// Audio: the sounds a parent put on the computer or allowed from Downloads, and nothing else.
import QtQuick
import "."

Item {
    id: audio
    property var list: []
    function load() { list = sh.songs() }
    readonly property var given: S.audio   // the parent may allow or remove a file while this is open
    onGivenChanged: load()
    Component.onCompleted: load()
    readonly property bool wide: width > 620

    component Round: Tap {
        property string icon
        property bool main: false
        width: main ? 68 : 48; height: width; ringRadius: width / 2
        Rectangle { anchors.fill: parent; radius: parent.pressed ? 14 : width / 2; color: parent.main ? Theme.accent : parent.hovered ? Theme.s3 : "transparent" }
        Gl { anchors.centerIn: parent; size: parent.main ? 26 : 20; name: parent.icon; color: parent.main ? Theme.accentText : Theme.text }
    }

    // what is playing
    Rectangle {
        id: now
        visible: audio.wide
        x: 8; y: 0; width: visible ? 300 : 0; height: parent.height - 8
        radius: 24; color: Theme.s2
        Column {
            anchors.centerIn: parent
            width: parent.width - 40
            spacing: 14
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(220, parent.width, audio.height - 230); height: width; radius: 32; color: Theme.tonal
                Gl { anchors.centerIn: parent; size: parent.width * 0.42; name: "audio"; color: Theme.tonalText }
            }
            Label { width: parent.width; horizontalAlignment: Text.AlignHCenter; text: M.track || "Nothing playing"; size: 17; font.weight: Font.DemiBold; elide: Text.ElideRight }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 12
                Round { icon: "prev"; anchors.verticalCenter: parent.verticalCenter; onClicked: sh.musicStep(-1) }
                Round { icon: M.track && !M.paused ? "pause" : "play"; main: true; onClicked: sh.musicToggle() }
                Round { icon: "next"; anchors.verticalCenter: parent.verticalCenter; onClicked: sh.musicStep(1) }
            }
        }
    }

    ListView {
        x: now.width + (audio.wide ? 16 : 8); width: parent.width - x - 8; height: parent.height - 8
        clip: true
        model: audio.list
        spacing: 3
        boundsBehavior: Flickable.StopAtBounds
        delegate: Tap {
            width: ListView.view.width; height: 60; ringRadius: 16
            onClicked: sh.musicPlay(index)
            Rectangle { anchors.fill: parent; radius: M.trackAt === index ? 30 : 12; color: M.trackAt === index ? Theme.sel : parent.hovered ? Theme.s3 : Theme.s2 }
            Rectangle {
                x: 12; anchors.verticalCenter: parent.verticalCenter; width: 36; height: 36; radius: 18; color: Theme.tonal
                Gl { anchors.centerIn: parent; size: 16; name: M.trackAt === index && !M.paused ? "pause" : "play"; color: Theme.tonalText }
            }
            Label { x: 60; y: 11; width: parent.width - 76; text: modelData.name; size: 14; font.weight: Font.Medium; elide: Text.ElideRight }
            Muted { x: 60; y: 33; width: parent.width - 76; text: modelData.parent ? "From your parent" : "Downloaded, allowed by your parent"; size: 12; elide: Text.ElideRight }
        }
    }
    Column {
        visible: audio.list.length === 0
        x: now.width; width: parent.width - x; anchors.verticalCenter: parent.verticalCenter
        spacing: 10
        Gl { anchors.horizontalCenter: parent.horizontalCenter; size: 40; name: "audio"; color: Theme.text3 }
        Muted { width: parent.width - 40; x: 20; horizontalAlignment: Text.AlignHCenter; text: "Audio your parent allows shows up here." }
    }
}
