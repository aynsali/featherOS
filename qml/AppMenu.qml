// Right click on a shelf icon: bring the app forward, tuck it away or quit it.
import QtQuick
import "."

Rectangle {
    id: menu
    readonly property string app: M.menuApp || ""
    readonly property bool running: (M.running || []).indexOf(app) >= 0
    readonly property string title: (Theme.apps[app] && Theme.apps[app][0]) || ({videos: "Video", program: "Program", terminal: "Terminal", browser: "Browser"})[app] || app
    readonly property var items: running
        ? [["show", "eye", "Bring to front"], ["hide", "down", "Minimise"], ["quit", "close", "Quit"]]
        : [["show", "play", "Open"]]
    color: Theme.s3
    radius: 22
    border.width: 1
    border.color: Theme.line
    Component.onCompleted: sh.panelSize("appmenu", col.height + 16)
    Column {
        id: col
        y: 8; x: 8; width: parent.width - 16
        spacing: 2
        Item {
            width: parent.width; height: 44
            Art { x: 10; anchors.verticalCenter: parent.verticalCenter; size: 26; source: Theme.img("app", menu.app) }
            Label { x: 46; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 56; text: menu.title; font.weight: Font.DemiBold; elide: Text.ElideRight }
        }
        Rectangle { x: 8; width: parent.width - 16; height: 1; color: Theme.line2 }
        Repeater {
            model: menu.items
            Tap {
                width: col.width; height: 40; ringRadius: 14
                Accessible.name: modelData[2]
                onClicked: {
                    if (modelData[0] === "quit") sh.appQuit(menu.app)
                    else if (modelData[0] === "hide") sh.appHide(menu.app)
                    else sh.appShow(menu.app)
                }
                Rectangle { anchors.fill: parent; radius: 14; color: parent.hovered ? Theme.tint(Theme.text, 0.1) : "transparent" }
                Gl { x: 14; anchors.verticalCenter: parent.verticalCenter; size: 17; name: modelData[1]; color: modelData[0] === "quit" ? Theme.lesson : Theme.text }
                Label { x: 46; anchors.verticalCenter: parent.verticalCenter; text: modelData[2]; size: 14; color: modelData[0] === "quit" ? Theme.lesson : Theme.text }
            }
        }
    }
}
