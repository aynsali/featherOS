// One game chest. "lift" takes the lid from closed (0) to open (1); "shaking" rattles it first. The parts are
// drawn once and only moved and stretched, so it stays smooth on a slow computer.
import QtQuick
import "."

Item {
    id: chest
    property string tier: "wood"       // wood, silver, gold, gem
    property real lift: 0
    property bool shaking: false
    property real tilt: 0
    implicitWidth: 200; implicitHeight: 200
    width: implicitWidth; height: width

    component Part: Image {
        property string part
        anchors.fill: parent
        sourceSize: Qt.size(Math.round(width), Math.round(width))
        source: width > 0 ? Theme.img("gchest", chest.tier, part) : ""
    }
    Item {
        anchors.fill: parent
        rotation: chest.shaking ? shake.angle : chest.tilt
        transformOrigin: Item.Bottom
        Part { part: "back"; visible: chest.lift > 0.5; transform: Scale { origin.y: chest.height * 0.52; yScale: Math.max(0.001, (chest.lift - 0.5) * 2) } }
        Part { part: "hoard"; visible: chest.lift > 0.2 }
        Part { part: "base" }
        Part { part: "lid"; visible: chest.lift < 0.5; transform: Scale { origin.y: chest.height * 0.52; yScale: Math.max(0.001, 1 - chest.lift * 2) } }
    }
    QtObject { id: shake; property real angle: 0 }
    SequentialAnimation {
        running: chest.shaking; loops: Animation.Infinite
        NumberAnimation { target: shake; property: "angle"; to: 4; duration: 70 }
        NumberAnimation { target: shake; property: "angle"; to: -4; duration: 90 }
        NumberAnimation { target: shake; property: "angle"; to: 2.5; duration: 70 }
        NumberAnimation { target: shake; property: "angle"; to: 0; duration: 60 }
        PauseAnimation { duration: 90 }
    }
}
