// A place with nothing in it yet: a drawing of what belongs here, a short title, one sentence and at most one
// button. Three cases: nothing yet, nothing matches (give "Clear search"), went wrong (give "Try again").
import QtQuick
import "."

Item {
    id: empty
    property string picture: "tasks"    // web/empty-<picture>.svg
    property string title
    property string line
    property string action: ""
    property bool compact: false        // for a small card
    signal act()
    implicitWidth: 320
    implicitHeight: words.height + (compact ? 20 : 48)
    NumberAnimation on opacity { running: !S.calm; from: 0; to: 1; duration: 220 }
    Column {
        id: words
        anchors.centerIn: parent
        width: Math.min(380, parent.width - 24)
        spacing: empty.compact ? 4 : 8
        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            width: empty.compact ? 52 : 104; height: width
            sourceSize: Qt.size(width, height)
            source: Theme.img("pic", "empty-" + empty.picture)
        }
        Label { width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap; size: empty.compact ? 14 : 18; font.weight: Font.Bold; text: empty.title }
        Label { visible: empty.line !== ""; width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap; size: empty.compact ? 12 : 13; color: Theme.text2; text: empty.line }
        Item { visible: empty.action !== ""; width: 1; height: 4 }
        Cta { visible: empty.action !== ""; anchors.horizontalCenter: parent.horizontalCenter; small: empty.compact; label: empty.action; onClicked: empty.act() }
    }
}
