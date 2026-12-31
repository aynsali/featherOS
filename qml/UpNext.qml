// Widget: the next lesson, how far along its path is, and a way to start.
import QtQuick
import "."

Card {
    id: up
    height: body.height + 32
    property string pick    // the path the child chose
    readonly property var paths: Theme.tracks()
    readonly property bool own: paths.some(function (p) { return p.kind !== "" })
    readonly property var next: Theme.nextLesson(pick)
    readonly property string track: pick || (next ? next.track : paths.length ? paths[0].track : "Python")
    readonly property var all: (S.lessons || []).filter(function (x) { return x.track === up.track })
    readonly property int done: all.filter(function (x) { return x.done }).length

    Column {
        id: body
        x: 16; y: 16; width: parent.width - 32
        spacing: 6
        Item {
            width: parent.width; height: 20
            Label { anchors.verticalCenter: parent.verticalCenter; text: "Up next"; size: 12; font.weight: Font.Medium; color: Theme.accent }
            Muted { anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; visible: !!up.next; text: up.next ? "+" + up.next.xp + " XP" : ""; size: 12; wrapMode: Text.NoWrap }
        }
        Label { width: parent.width; text: up.next ? up.next.title : "Every lesson is finished"; size: 22; font.weight: Font.Medium; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight }
        Muted {
            width: parent.width; size: 12; elide: Text.ElideRight; wrapMode: Text.NoWrap
            text: !up.next ? "Well done" : (up.next.subject ? up.next.subject : up.next.track) + (up.next.chapter ? " · " + up.next.chapter : "") + (up.next.link ? " · download the class first" : up.next.video && !up.next.class_done ? " · starts with a video" : up.next.mins ? " · " + up.next.mins + " min" : "")
        }
        Item { width: 1; height: 2 }
        Bar { width: parent.width; value: up.done / Math.max(1, up.all.length) }
        Muted { text: up.done + " of " + up.all.length + " done"; size: 11 }
        Row {   // one chip per subject
            visible: up.own && up.paths.length > 1
            width: parent.width
            spacing: 4
            clip: true
            Repeater {
                model: up.paths.slice(0, 4)
                Tap {
                    width: Math.min(word.implicitWidth + 20, (body.width - 12) / Math.min(4, up.paths.length)); height: 28; ringRadius: 8
                    onClicked: up.pick = modelData.track
                    Rectangle { anchors.fill: parent; radius: 8; color: up.track === modelData.track ? Theme.tonal : parent.hovered ? Theme.s3 : Theme.s2 }
                    Label { id: word; anchors.centerIn: parent; width: Math.min(implicitWidth, parent.width - 12); elide: Text.ElideRight; text: modelData.name; size: 11; color: up.track === modelData.track ? Theme.tonalText : Theme.text2 }
                }
            }
        }
        Item { width: 1; height: 2 }
        Row {
            spacing: 8
            Cta { label: !up.next ? "All lessons" : up.next.link ? "Get class" : up.next.video && !up.next.class_done ? "Watch class" : "Start"; icon: "play"; onClicked: up.next ? sh.open("learn", up.next.id) : sh.open("learn") }
            Cta { visible: !!up.next; ghost: true; label: "All lessons"; onClicked: sh.open("learn") }
        }
    }
}
