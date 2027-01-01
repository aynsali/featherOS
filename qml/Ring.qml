import QtQuick
import QtQuick.Shapes
import "."

Shape {
    id: r
    property real radius_
    property color colour: Theme.accent
    property real thick: 15
    property real value: 0
    property bool glide: true     // off for readings that change every few seconds
    width: 200
    height: 200
    layer.enabled: true
    layer.samples: 4
    ShapePath {
        strokeColor: Theme.tint(r.colour, 0.18); strokeWidth: r.thick; fillColor: "transparent"
        PathAngleArc { centerX: r.width / 2; centerY: r.height / 2; radiusX: r.radius_; radiusY: r.radius_; startAngle: -90; sweepAngle: 360 }
    }
    ShapePath {
        strokeColor: sweep.sweepAngle > 0.5 ? r.colour : "transparent"; strokeWidth: r.thick; fillColor: "transparent"; capStyle: ShapePath.RoundCap
        PathAngleArc {
            id: sweep
            centerX: r.width / 2; centerY: r.height / 2; radiusX: r.radius_; radiusY: r.radius_; startAngle: -90
            sweepAngle: 360 * Math.max(0, Math.min(1, r.value))
            Behavior on sweepAngle { enabled: r.glide; NumberAnimation { duration: 700; easing.type: Easing.OutCubic } }
        }
    }
}
