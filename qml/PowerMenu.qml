// The power button's own screen: what to do with the computer. On the lock screen there is nothing to lock.
import QtQuick
import "."

Rectangle {
    id: menu
    color: "#f20c1014"
    focus: true
    readonly property var choices: [["lock", "Lock", "break"], ["moon", "Sleep", "sleep"], ["restart", "Restart", "reboot"], ["power", "Shut down", "off"]]
    function choose(action) {
        sh.powerClose()
        if (action === "break") sh.breakStart()
        else Theme.act("power", {action: action})
    }
    Connections {
        target: sh
        function onPowerShown() { menu.forceActiveFocus(); arrive.go() }
    }
    Keys.onEscapePressed: sh.powerClose()
    MouseArea { anchors.fill: parent; onClicked: sh.powerClose() }
    Enter { id: arrive; item: face; time: 220 }
    Item {
        id: face
        anchors.fill: parent
        Column {
            anchors.centerIn: parent
            spacing: 36
            Label { anchors.horizontalCenter: parent.horizontalCenter; text: Theme.time(M.now); size: 44; font.weight: Font.Medium; color: "#ffffff" }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 28
                Repeater {
                    model: menu.choices.filter(function (c) { return c[2] !== "break" || !S.lock })
                    Tap {
                        id: pick
                        width: 132; height: 140
                        ringRadius: 28
                        dip: pressed ? 0.95 : 1
                        Accessible.role: Accessible.Button
                        Accessible.name: modelData[1]
                        onClicked: menu.choose(modelData[2])
                        Rectangle {
                            id: disc
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: 96; height: 96
                            radius: pick.pressed ? 22 : pick.hovered ? 48 : 32
                            Behavior on radius { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
                            color: pick.hovered ? Theme.accent : Theme.tonal
                            Gl { anchors.centerIn: parent; name: modelData[0]; size: 38; color: pick.hovered ? Theme.accentText : Theme.tonalText }
                        }
                        Label { anchors.horizontalCenter: parent.horizontalCenter; anchors.bottom: parent.bottom; anchors.bottomMargin: 6; text: modelData[1]; size: 15; color: "#ffffff" }
                    }
                }
            }
            Cta { anchors.horizontalCenter: parent.horizontalCenter; ghost: true; label: "Cancel"; onClicked: sh.powerClose() }
        }
    }
}
