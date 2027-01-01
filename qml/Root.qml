import QtQuick
import "."

Item {
    id: root
    property string view
    property string arg
    readonly property bool isApp: view.indexOf("app:") === 0
    readonly property var names: ({desktop: "Desktop", shelf: "Shelf", launcher: "Launcher", quick: "Quick", calendar: "Calendar", toast: "Toast", osd: "Osd", shot: "Shot", appmenu: "AppMenu", lock: "Lock", prayer: "Prayer", moment: "Moment", powermenu: "PowerMenu"})
    function openArg(a) { if (page.item && page.item.openArg) page.item.openArg(a) }
    function setMaxed(on) { if (page.item && page.item.setMaxed) page.item.setMaxed(on) }
    function pressAt(x, y, right) { if (page.item && page.item.pressAt) page.item.pressAt(x, y, right) }
    Loader {
        id: page
        anchors.fill: parent
        focus: true
        active: M.live || ["desktop", "shelf", "lock", "toast"].indexOf(root.view) < 0
        source: root.isApp ? "AppWindow.qml" : (root.names[root.view] || "Desktop") + ".qml"
        // the lower corners of a round panel stay see-through: nothing behind the panel is painted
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
