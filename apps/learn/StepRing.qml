// A progress ring, drawn once for each value.
import QtQuick
import FeatherUI 1.0

Canvas {
    id: ring
    property real value: 0
    property color tint: Theme.accent
    property color track: Theme.line2
    property real line: 6
    width: 56; height: 56
    onValueChanged: requestPaint()
    onTintChanged: requestPaint()
    onTrackChanged: requestPaint()
    onPaint: {
        var c = getContext("2d"), r = width / 2 - line / 2
        c.reset(); c.lineWidth = line; c.lineCap = "round"
        c.strokeStyle = track; c.beginPath(); c.arc(width / 2, height / 2, r, 0, 2 * Math.PI); c.stroke()
        if (value > 0) { c.strokeStyle = tint; c.beginPath(); c.arc(width / 2, height / 2, r, -Math.PI / 2, -Math.PI / 2 + 2 * Math.PI * Math.min(1, value)); c.stroke() }
    }
}
