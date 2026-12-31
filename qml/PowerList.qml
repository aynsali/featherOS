import QtQuick
import "."

Column {
    id: power
    signal chosen()
    spacing: 2
    Repeater {
        model: [["lock", "Take a break", "break"], ["moon", "Sleep", "sleep"], ["restart", "Restart", "reboot"], ["power", "Shut down", "off"], ["x", "Log out", "logout"]]
        ListItem {
            width: power.width
            icon: modelData[0]; title: modelData[1]
            onClicked: {
                var a = modelData[2]
                power.chosen()
                a === "break" ? sh.breakStart() : a === "logout" ? sh.logout() : Theme.act("power", {action: a})
            }
        }
    }
}
