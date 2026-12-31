// How the computer is doing. It is only measured while this tab is on screen.
import QtQuick
import "."

Item {
    id: lap
    implicitHeight: 186
    property bool live: false
    property var v: ({cpu: 0, mem: 0, memTotal: 0, disk: 0, diskTotal: 0, up: 0, system: ""})
    function read() { v = sh.laptop() }
    onLiveChanged: if (live) read()
    Timer { interval: 2000; repeat: true; running: lap.live; onTriggered: lap.read() }
    function gb(n) { return n < 10 ? n.toFixed(1) + " GB" : Math.round(n) + " GB" }
    readonly property real w: (width - 30) / 4

    Gauge { width: lap.w; title: "Processor"; value: lap.v.cpu; text: Math.round(lap.v.cpu * 100) + "%" }
    Gauge { x: lap.w + 10; width: lap.w; title: "Memory of " + lap.gb(lap.v.memTotal); value: lap.v.mem / Math.max(0.1, lap.v.memTotal); text: lap.gb(lap.v.mem); colour: Theme.lesson }
    Gauge { x: 2 * (lap.w + 10); width: lap.w; title: "Storage of " + lap.gb(lap.v.diskTotal); value: lap.v.disk / Math.max(0.1, lap.v.diskTotal); text: lap.gb(lap.v.disk); colour: "#8ab8ff" }
    Gauge { x: 3 * (lap.w + 10); width: lap.w; title: M.batt < 0 ? "Battery" : M.charging ? "Battery, charging" : "Battery"; value: M.batt < 0 ? 0 : M.batt / 100; text: M.batt < 0 ? "None" : M.batt + "%"; colour: Theme.streak }
    Box {
        y: 150; width: parent.width; height: 36
        Muted { y: -2; text: lap.v.system; size: 12.5 }
        Muted { y: -2; anchors.right: parent.right; text: "Up " + Theme.hm(lap.v.up); size: 12.5; wrapMode: Text.NoWrap }
    }
}
