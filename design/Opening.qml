// One chest opening, for a recording.
import QtQuick
import "../qml"

Item {
    Component.onCompleted: { Reward.base = S.base; Reward.calm = false; Qt.callLater(scene.open) }
    ChestOpening { id: scene; anchors.fill: parent }
}
