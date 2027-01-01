// The one button for taking a reward: gold with a chest while something waits, quiet when there is nothing.
import QtQuick
import "."

Tap {
    id: rb
    property bool waiting: true
    property int count: 0
    property string label: "Open chest"
    property bool stacked: false     // chest over the word, for a square piece
    property string tier: ""         // wood, silver, gold or gem: the chest that is waiting
    readonly property var c: Reward.coin
    implicitHeight: Reward.size.button
    implicitWidth: row.implicitWidth + 40
    height: implicitHeight; width: implicitWidth
    ringRadius: stacked ? Reward.shape.row : height / 2
    enabled: waiting
    Accessible.name: label + (waiting && count > 1 ? ", " + count + " waiting" : "")
    Rectangle {   // the glow, only while something waits
        visible: rb.waiting
        anchors.fill: parent; anchors.margins: -5; radius: rb.ringRadius + 5
        color: "transparent"; border.width: 5; border.color: Theme.tint(rb.c.glow, 0.45)
        SequentialAnimation on opacity {
            running: rb.waiting && rb.visible && !Reward.calm; loops: 6
            NumberAnimation { from: 1; to: 0.25; duration: 700; easing.type: Easing.InOutSine }
            NumberAnimation { from: 0.25; to: 1; duration: 700; easing.type: Easing.InOutSine }
        }
    }
    Rectangle {
        anchors.fill: parent; radius: rb.ringRadius
        color: rb.waiting ? rb.c.fill : Reward.surface.raised
        border.width: rb.waiting ? 2 : 1; border.color: rb.waiting ? rb.c.line : Reward.surface.line
    }
    Grid {
        id: row
        anchors.centerIn: parent
        columns: rb.stacked ? 1 : 2; spacing: rb.stacked ? 4 : 9
        horizontalItemAlignment: Grid.AlignHCenter; verticalItemAlignment: Grid.AlignVCenter
        Image { width: rb.stacked ? 38 : 30; height: width; sourceSize: Qt.size(width, height); source: rb.tier && rb.waiting ? Theme.img("gchest", rb.tier, "closed") : Theme.img("chest", rb.waiting ? "closed" : "empty") }
        Label {
            text: rb.waiting ? rb.label + (rb.count > 1 ? " · " + rb.count : "") : "Chest empty"
            size: rb.stacked ? 12 : 15; font.weight: Font.Bold; color: rb.waiting ? rb.c.onFill : Reward.surface.text2
        }
    }
}
