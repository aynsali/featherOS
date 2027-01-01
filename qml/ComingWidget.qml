// Widget, on big screens: the lessons that come after the next one.
import QtQuick
import "."

Card {
    id: cw
    clip: true
    property string skip
    readonly property int room: Math.max(0, Math.floor((height - 52) / 62))
    readonly property var list: (S.lessons || []).filter(function (l) { return !l.done && !l.locked && l.id !== cw.skip }).slice(0, room)
    function group(kind) { return kind === "deeni" ? "ilm" : kind === "extra" ? "build" : kind ? "academic" : "" }
    function plain(s) { return (s || "").replace(/[\/|]/g, " ") || "x" }
    readonly property real rowHeight: Math.max(56, Math.min(84, Math.floor((height - 52) / Math.max(1, list.length)) - 6))
    Label { x: 20; y: 16; text: "Coming up"; size: 15; font.weight: Font.DemiBold }
    Muted { visible: cw.list.length === 0; x: 20; y: 48; width: parent.width - 40; wrapMode: Text.Wrap; text: "Nothing else is waiting." }
    Column {
        x: 10; y: 46; width: parent.width - 20; spacing: 6
        Repeater {
            model: cw.list
            Tap {
                width: parent.width; height: cw.rowHeight; ringRadius: 20
                Accessible.name: modelData.title
                onClicked: sh.open("learn", modelData.id)
                Rectangle { anchors.fill: parent; radius: 20; color: Theme.s3 }
                Image {
                    x: 10; anchors.verticalCenter: parent.verticalCenter; width: 36; height: 36; sourceSize: Qt.size(36, 36)
                    readonly property string name: cw.plain(modelData.subject || modelData.track)
                    source: Theme.img("badge", "" + (255 + index * 47) % 360, name + "|" + cw.group(modelData.kind) + "|" + name)
                }
                Column {
                    x: 56; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 66
                    Label { width: parent.width; text: modelData.title; size: 13; font.weight: Font.DemiBold; elide: Text.ElideRight; wrapMode: Text.NoWrap }
                    Muted { width: parent.width; size: 11; elide: Text.ElideRight; wrapMode: Text.NoWrap; text: (modelData.subject || modelData.track) + (modelData.mins ? " · " + modelData.mins + " min" : "") }
                }
            }
        }
    }
}
