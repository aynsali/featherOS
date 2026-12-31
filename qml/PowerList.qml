import QtQuick
import "."

Column {
    id: power
    signal chosen()
    spacing: 10
    Repeater {
        model: [["lock", "Take a break", "Locks and pauses your time", "break"], ["x", "Log out", "Back to the login screen", "logout"],
                ["moon", "Sleep", "Pause the computer", "sleep"], ["restart", "Restart", "", "reboot"], ["power", "Shut down", "", "off"]]
        ListItem {
            width: power.width
            icon: modelData[0]; title: modelData[1]; sub: modelData[2]
            onClicked: {
                var a = modelData[3]
                power.chosen()
                a === "break" ? sh.breakStart() : a === "logout" ? sh.logout() : Theme.act("power", {action: a})
            }
        }
    }
}
