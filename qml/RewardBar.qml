// A progress bar in a reward colour.
import QtQuick
import "."

Rectangle {
    id: bar
    property string meaning: "xp"
    property real value: 0
    property real thick: Reward.progress.bar
    property color track: Reward.of(meaning).tint
    height: thick; implicitHeight: thick; radius: thick / 2
    color: track
    Rectangle {
        width: bar.value > 0 ? Math.max(bar.thick, parent.width * Math.min(1, bar.value)) : 0
        height: parent.height; radius: parent.radius
        color: Theme.losing && bar.meaning === "xp" ? "#ff6b6b" : Reward.of(bar.meaning).bar
        Behavior on width { enabled: !Reward.calm; NumberAnimation { duration: Reward.motion.fill; easing.type: Easing.OutCubic } }
    }
}
