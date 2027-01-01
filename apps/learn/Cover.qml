// A drawn cover for a curriculum or a unit, with rounded corners.
import QtQuick
import FeatherUI 1.0

Image {
    id: cover
    property int hue: 260
    property string topic           // the curriculum: it decides the drawing
    property string seed: topic     // the unit, when this is one of the curriculum's parts
    property string group           // which learning app
    property string icon: ""
    property int corner: 18
    property bool fade: false       // melt into what is on the left
    function plain(s) { return (s || "").replace(/[\/|]/g, " ") || "x" }
    source: width > 0 && height > 0 ? Theme.img("cover", "" + hue, plain(topic) + "|" + group + "|" + plain(seed)) + "/" + corner + (fade ? "/fade" : "") : ""
    sourceSize: Qt.size(Math.round(width), Math.round(height))
    Rectangle {
        visible: cover.icon !== ""
        x: 8; y: 8; width: 32; height: 32; radius: 16
        color: "#99000000"
        Gl { anchors.centerIn: parent; size: 17; name: cover.icon || "spark"; color: "#ffffff" }
    }
}
