import QtQuick
import "."

Item {
    id: root
    property string view
    property string arg
    readonly property bool isApp: view.indexOf("app:") === 0
    readonly property var names: ({desktop: "Desktop", rail: "Rail", dock: "Dock", island: "Island", pop: "Pop", launcher: "Launcher", lock: "Lock", corner: "Corner", osd: "Osd"})
    function openArg(a) { if (page.item && page.item.openArg) page.item.openArg(a) }
    Loader {
        id: page
        anchors.fill: parent
        focus: true
        active: M.live || root.view === "launcher"
        source: root.isApp ? "AppWindow.qml" : (root.names[root.view] || "Desktop") + ".qml"
        onLoaded: {
            if (root.isApp) item.app = root.view.slice(4)
            if (root.arg && item.openArg) item.openArg(root.arg)
        }
    }
    // said on screen until the first news arrives from featherd, so a fault is never just a blank screen
    Label {
        visible: root.view === "desktop" && !M.live
        anchors.centerIn: parent
        color: "#a7b3ad"
        text: "Starting Feather. If this stays, press Super+Shift+E to log out."
    }
}
