// The small inside curve where the pop-up meets the bar.
import QtQuick
import "."

Canvas {
    id: f
    property bool below: false
    property color color: Theme.frame
    width: 20
    height: 20
    property real grow: 1      // 0 to 1, shrinking toward the corner that touches both surfaces
    property bool atLeft: false  // that corner is on the left
    transform: Scale { origin.x: f.atLeft ? 0 : 20; origin.y: f.below ? 0 : 20; xScale: f.grow; yScale: f.grow }
    antialiasing: true
    property bool mirror: false
    onMirrorChanged: requestPaint()
    onColorChanged: requestPaint()
    onPaint: {
        var c = getContext("2d")
        c.reset()
        c.fillStyle = f.color
        if (f.mirror) { c.translate(20, 0); c.scale(-1, 1) }
        c.beginPath()
        if (f.below) { c.moveTo(20, 20); c.lineTo(20, 0); c.lineTo(0, 0); c.arc(0, 20, 20, -Math.PI / 2, 0, false) }
        else { c.moveTo(20, 0); c.lineTo(20, 20); c.lineTo(0, 20); c.arc(0, 0, 20, Math.PI / 2, 0, true) }
        c.fill()
    }
}
