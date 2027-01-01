import QtQuick
import "."

Row {
    id: pips
    property string shape: "star"
    property int count: 0
    property int max: 3
    property color lit: shape === "star" ? (Theme.light ? "#e0a100" : "#ffc94d") : Theme.lesson
    property int size: 20
    spacing: 2
    Repeater {
        model: Math.max(pips.count, pips.max)
        Gl { name: pips.shape + "-fill"; size: pips.size; color: index < pips.count ? pips.lit : Theme.light ? "#c6d0cb" : "#3a4440" }
    }
}
