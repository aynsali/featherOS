// A badge in one of the materials. A band of light crosses it when it is earned or opened.
import QtQuick
import "."

Item {
    id: bf
    property string material: "bronze"
    property int size: 96
    property int steps: 0
    property bool locked: false
    width: size; height: size
    function shine() { if (!Reward.calm && !locked) sweep.restart() }
    Image {
        anchors.fill: parent
        sourceSize: Qt.size(bf.size, bf.size)
        source: Theme.img("tier", bf.material, (bf.locked ? (bf.size <= 40 ? "locked-small" : "locked") : (bf.size <= 40 ? "small" : "full")) + "/" + bf.steps)
    }
    Item {
        anchors.centerIn: parent; width: bf.size * 0.56; height: bf.size * 0.56; clip: true
        Rectangle { id: band; x: -width * 2; y: -bf.size * 0.2; width: bf.size * 0.12; height: bf.size; rotation: 28; color: "#ffffff"; opacity: 0.45; visible: sweep.running }
        NumberAnimation { id: sweep; target: band; property: "x"; from: -bf.size * 0.3; to: bf.size * 0.8; duration: Reward.motion.celebrate * 0.6; easing.type: Easing.InOutSine }
    }
}
