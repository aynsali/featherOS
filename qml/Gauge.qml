// One ring gauge of the Laptop tab.
import QtQuick
import QtQuick.Shapes
import "."

Box {
    id: g
    property real value: 0      // 0 to 1
    property string text
    property color colour: Theme.accent
    height: 140
    Item {
        anchors.horizontalCenter: parent.horizontalCenter
        width: 86; height: 86
        y: 6
        Shape {
            anchors.fill: parent
            layer.enabled: true
            layer.samples: 4
            ShapePath {
                strokeColor: Theme.line; strokeWidth: 7; fillColor: "transparent"
                PathAngleArc { centerX: 43; centerY: 43; radiusX: 37; radiusY: 37; startAngle: 0; sweepAngle: 360 }
            }
            ShapePath {
                strokeColor: g.value > 0.004 ? g.colour : "transparent"; strokeWidth: 7; fillColor: "transparent"; capStyle: ShapePath.RoundCap
                PathAngleArc {
                    centerX: 43; centerY: 43; radiusX: 37; radiusY: 37; startAngle: -90
                    sweepAngle: 360 * Math.max(0, Math.min(1, g.value))
                    Behavior on sweepAngle { NumberAnimation { duration: 800; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
                }
            }
        }
        Label { anchors.centerIn: parent; text: g.text; size: 16; font.weight: Font.Bold }
    }
}
