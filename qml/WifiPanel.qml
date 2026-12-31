// Wi-Fi networks, for the status pop-up and the Settings app.
import QtQuick
import "."

Column {
    id: wifi
    property var nets           // undefined while looking
    property string problem: ""  // why there is no list
    property var passFor: null
    property int limit: 8
    signal wantsKeys()          // a password is about to be typed
    spacing: 10
    function load() { sh.call("net_list", {}, function (ok, d) { wifi.problem = ok ? "" : String(d); wifi.nets = ok ? d : [] }) }
    function join(n, pass) {
        sh.note("Connecting to " + n.name + "…")
        Theme.act("net_connect", {id: n.id, passphrase: pass}, function (ok) { sh.note(ok ? "Connected to " + n.name : "Could not connect to " + n.name); wifi.load() })
        wifi.passFor = null
    }
    Muted { visible: wifi.nets === undefined; text: "Looking…" }
    Muted {
        visible: !!wifi.nets && wifi.nets.length === 0
        width: wifi.width; wrapMode: Text.WordWrap
        text: wifi.problem || "No networks found."
    }
    Repeater {
        model: wifi.nets ? wifi.nets.slice(0, wifi.limit) : []
        ListItem {
            width: wifi.width
            icon: "wifi"; title: modelData.name; on: modelData.on
            sub: modelData.on ? "Connected" : modelData.known ? "Saved" : modelData.secure ? "Password needed" : "Open"
            onClicked: {
                if (!modelData.secure || modelData.known || modelData.on) return wifi.join(modelData, "")
                wifi.passFor = modelData
                wifi.wantsKeys()
                pass.take()
            }
        }
    }
    Row {
        visible: wifi.passFor !== null
        spacing: 8
        Field { id: pass; width: wifi.width - joinBtn.width - 8; height: 34; secret: true; hint: "Wi-Fi password"; onAccepted: wifi.join(wifi.passFor, text) }
        Cta { id: joinBtn; small: true; label: "Join"; onClicked: wifi.join(wifi.passFor, pass.text) }
    }
}
