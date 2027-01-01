// The streak's flame: unlit until today's first lesson, then burning, and grander at 7, 30 and 100 days.
import QtQuick
import "."

Item {
    id: sf
    property int days: 0
    property bool lit: days > 0
    readonly property int step: !lit ? 0 : days >= 100 ? 4 : days >= 30 ? 3 : days >= 7 ? 2 : 1
    implicitWidth: 92; implicitHeight: 100
    width: implicitWidth; height: implicitHeight
    function pop() { if (!Reward.calm) popping.restart() }

    component Layer: Image {
        property string part
        anchors.fill: parent
        sourceSize: Qt.size(Math.round(width), Math.round(height))
        source: width > 0 ? Theme.img("flame", "" + sf.step, part) : ""
        transformOrigin: Item.Bottom
    }
    Item {
        id: body
        anchors.fill: parent
        transformOrigin: Item.Bottom
        Image {
            visible: sf.step >= 4
            anchors.centerIn: parent; width: parent.width * 1.55; height: width; sourceSize: Qt.size(width, height)
            source: visible ? Theme.img("rays", "ffcf4d") : ""
        }
        Layer {
            id: outer; part: sf.step ? "outer" : "all"
            SequentialAnimation on scale {
                running: sf.step > 0 && sf.visible && !Reward.calm; loops: Animation.Infinite
                NumberAnimation { to: 1.035; duration: 620; easing.type: Easing.InOutSine }
                NumberAnimation { to: 0.985; duration: 540; easing.type: Easing.InOutSine }
            }
        }
        Layer {
            visible: sf.step > 0; part: "inner"
            SequentialAnimation on rotation {
                running: sf.step > 0 && sf.visible && !Reward.calm; loops: Animation.Infinite
                NumberAnimation { to: 2.5; duration: 450; easing.type: Easing.InOutSine }
                NumberAnimation { to: -2.5; duration: 520; easing.type: Easing.InOutSine }
            }
        }
    }
    SequentialAnimation {
        id: popping
        NumberAnimation { target: body; property: "scale"; to: 1.32; duration: 180; easing.type: Easing.OutCubic }
        NumberAnimation { target: body; property: "scale"; to: 1; duration: 320; easing.type: Easing.OutBack }
    }
}
