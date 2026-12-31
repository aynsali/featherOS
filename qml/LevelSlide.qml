// Volume or brightness: reads the level, then sets it while dragged.
import QtQuick
import "."

Column {
    id: lv
    property string kind: "sound"   // or "display"
    property var level              // undefined while looking, null when there is none
    spacing: 10
    function load() { sh.call(kind === "sound" ? "sys.volume" : "brightness", {}, function (ok, d) { lv.level = ok ? d : null }) }
    Muted { visible: lv.level === undefined; text: "Looking…" }
    Muted { visible: lv.level === null; text: lv.kind === "sound" ? "No sound device found." : "This screen has no software brightness." }
    Slide {
        visible: typeof lv.level === "number"
        width: lv.width
        icon: lv.kind === "display" ? "sun" : "vol"
        low: lv.kind === "display" ? 10 : 0
        value: typeof lv.level === "number" ? lv.level : 0
        onMoved: function (v) { sh.call(lv.kind === "sound" ? "sys.volume" : "brightness", {value: v}, function () {}) }
    }
}
