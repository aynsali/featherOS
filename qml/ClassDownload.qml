// A class the parent sent as a YouTube link: one button fetches it. The child never sees or types an address.
import QtQuick
import "."

Column {
    id: dl
    property string topic
    property bool busy: false
    property int got: 0
    property string error: ""
    property color ink: Theme.text    // on a dark banner the words are white
    spacing: 8
    Cta {
        visible: !dl.busy
        anchors.horizontalCenter: parent.horizontalCenter
        label: dl.error ? "Try the download again" : "Download class"
        icon: "download"
        onClicked: Theme.act("class_download", {id: dl.topic})
    }
    Label { visible: dl.busy; anchors.horizontalCenter: parent.horizontalCenter; text: dl.got > 0 ? "Downloading… " + dl.got + "%" : "Getting ready to download…"; size: 14; font.weight: Font.Medium; color: dl.ink }
    Bar { visible: dl.busy; width: parent.width; value: dl.got / 100 }
    Label { visible: !dl.busy && !!dl.error; width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap; maximumLineCount: 3; elide: Text.ElideRight; text: dl.error; size: 12; color: dl.ink === Theme.text ? Theme.lesson : "#ffdad6" }
}
