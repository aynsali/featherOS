// The round picture of a curriculum or a unit, with how much of it is done drawn round it.
import QtQuick
import FeatherUI 1.0

Item {
    id: badge
    property int hue: 260
    property string topic
    property string seed: topic
    property string group
    property real value: 0
    property color tint: Theme.accent
    property bool shut: false
    property int size: 96
    property int number: 0          // a unit shows its number on a medal of its own instead of the subject's picture
    width: size; height: size
    function plain(s) { return (s || "").replace(/[\/|]/g, " ") || "x" }
    StepRing { anchors.fill: parent; line: 5; tint: badge.tint; value: badge.value }
    Image {
        anchors.centerIn: parent; width: badge.size - 16; height: width
        sourceSize: Qt.size(width, height)
        source: badge.number > 0 ? Theme.img("unit", "" + badge.hue, "" + badge.number) : Theme.img("badge", "" + badge.hue, badge.plain(badge.topic) + "|" + badge.group + "|" + badge.plain(badge.seed))
        opacity: badge.shut ? 0.45 : 1
    }
    Label { visible: badge.number > 0; anchors.centerIn: parent; anchors.verticalCenterOffset: -1; text: badge.number; size: badge.size * 0.34; font.weight: Font.Bold; color: "#ffffff" }
    Rectangle {
        visible: badge.shut
        anchors.right: parent.right; anchors.bottom: parent.bottom; width: 30; height: 30; radius: 15; color: Theme.s3
        Gl { anchors.centerIn: parent; size: 16; name: "lock"; color: Theme.text }
    }
}
