// Bluetooth, for the status pop-up and the Settings app.
import QtQuick
import "."

Column {
    id: bt
    property var info           // undefined while looking
    spacing: 10
    function load() { sh.call("bt_list", {}, function (ok, d) { bt.info = ok ? d : {present: false} }) }
    Muted { visible: bt.info === undefined; text: "Looking…" }
    Muted { visible: !!bt.info && bt.info.present === false; text: "This computer has no Bluetooth." }
    Cta {
        visible: !!bt.info && bt.info.present === true
        small: true; ghost: true; label: bt.info && bt.info.on ? "Turn off" : "Turn on"
        onClicked: Theme.act("bt_power", {on: !bt.info.on}, function () { bt.load() })
    }
    Repeater {
        model: bt.info && bt.info.devices ? bt.info.devices : []
        ListItem {
            width: bt.width
            icon: "bt"; title: modelData.name; on: modelData.on; sub: modelData.on ? "Connected" : "Paired"
            onClicked: Theme.act("bt_toggle", {id: modelData.id}, function () { bt.load() })
        }
    }
}
