// The next lesson: its picture, its name, one way to start.
import QtQuick
import "."

HomePiece {
    id: hl
    readonly property var next: Theme.nextLesson("")
    function plain(s) { return (s || "").replace(/[\\/|]/g, " ") || "x" }
    readonly property string subject: next ? next.subject || next.track : ""
    readonly property string group: !next ? "" : next.kind === "deeni" ? "ilm" : next.kind === "extra" ? "build" : next.kind ? "academic" : ""
    // the artwork has its own ground for each subject: blues, greens and warm tones
    readonly property int hue: { var n = 0; for (var i = 0; i < subject.length; i++) n += subject.charCodeAt(i); return [205, 170, 28, 45, 188][n % 5] }
    says: next ? "Start " + next.title : "Lessons"
    onClicked: next ? sh.open("learn", next.id) : sh.open("learn")
    Image {
        x: 14; y: 14; width: parent.width - 28; height: words.y - 24
        sourceSize: Qt.size(width, height)
        source: width > 0 && height > 0 ? Theme.img("cover", "" + hl.hue, hl.plain(hl.subject) + "|" + hl.group + "|" + hl.plain(hl.subject)) + "/22" : ""
    }
    Column {   // sits on the button, however tall the two names are
        id: words
        x: 22; y: parent.height - 72 - height; width: parent.width - 44; spacing: 2
        Label { width: parent.width; text: hl.next ? hl.next.title : "All finished"; size: 22; font.weight: Font.Bold; color: Reward.surface.text; elide: Text.ElideRight; wrapMode: Text.NoWrap }
        Label { width: parent.width; text: hl.subject || "Well done"; size: 13; color: Reward.surface.text2; elide: Text.ElideRight; wrapMode: Text.NoWrap }
    }
    GameButton {
        x: 18; y: parent.height - 64; width: parent.width - 36; implicitHeight: 52; meaning: "xp"; icon: "play"
        label: !hl.next ? "Lessons" : hl.next.link ? "Get the class" : hl.next.video && !hl.next.class_done ? "Watch" : "Start"
        onClicked: hl.clicked()
    }
}
