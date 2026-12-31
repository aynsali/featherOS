// One Feather window: 30 px corners, a hairline edge and its own title bar with the three lights.
import QtQuick
import "."

Item {
    id: win
    property string app
    property string pending
    property string sub: ""
    function openArg(a) { if (page.item && page.item.openArg) page.item.openArg(a); else pending = a }
    readonly property bool study: ["academic", "ilm", "build"].indexOf(app) >= 0
    readonly property bool active: Window.active

    Rectangle { anchors.fill: parent; radius: 30; color: Theme.frame; antialiasing: true }

    Item {
        id: bar
        width: parent.width
        height: 58
        MouseArea {
            anchors.fill: parent
            property point down
            property bool moved: false
            onPressed: function (m) { down = Qt.point(m.x, m.y); moved = false }
            onPositionChanged: function (m) { if (!moved && pressed && Math.abs(m.x - down.x) + Math.abs(m.y - down.y) > 5) { moved = true; sh.winDrag(win.app) } }
            onDoubleClicked: sh.winMax(win.app)
        }
        Row {
            id: lights
            x: 14; anchors.verticalCenter: parent.verticalCenter
            spacing: 0
            HoverHandler { id: over }
            Repeater {
                model: [["#ff5f57", "x"], ["#febc2e", "min"], ["#28c840", "max"]]
                Item {
                    width: 22; height: 30
                    Rectangle {
                        anchors.centerIn: parent
                        width: 14; height: 14; radius: 7; antialiasing: true
                        color: !win.active && !over.hovered ? Theme.line2 : press.pressed ? Qt.darker(modelData[0], 1.2) : modelData[0]
                        // what the light does, shown while the pointer is over the three
                        Item {
                            visible: over.hovered
                            anchors.centerIn: parent
                            width: 8; height: 8
                            Repeater {
                                model: modelData[1] === "x" ? [45, -45] : modelData[1] === "min" ? [0] : [0, 90]
                                Rectangle { anchors.centerIn: parent; width: 8; height: 1.4; radius: 0.7; rotation: modelData; color: "#99000000"; antialiasing: true }
                            }
                        }
                    }
                    MouseArea {
                        id: press
                        anchors.fill: parent
                        onClicked: modelData[1] === "x" ? sh.winClose(win.app) : modelData[1] === "min" ? sh.winMin(win.app) : sh.winMax(win.app)
                    }
                }
            }
        }
        Row {
            x: 96; anchors.verticalCenter: parent.verticalCenter
            spacing: 10
            Label { id: name; text: (Theme.apps[win.app] || ["", ""])[0]; size: 17; font.weight: Font.DemiBold }
            Muted { anchors.baseline: name.baseline; text: (Theme.apps[win.app] || ["", ""])[1]; size: 13; wrapMode: Text.NoWrap }
        }
    }
    Rectangle { y: 58; width: parent.width; height: 1; color: Theme.line }

    Enter { item: body; rise: 14; from: 0.98; time: 500 }
    Item {
        id: body
        y: 59
        width: parent.width
        height: parent.height - y
        Loader {
            id: page
            anchors.fill: parent
            anchors.margins: win.study ? 0 : 20
            focus: true
            source: win.app ? ({academic: "Academic", ilm: "Ilm", build: "Build", learn: "Learn", arena: "Arena", rewards: "Rewards", quran: "Quran", code: "Code", notes: "Notes", parent: "ParentPage", settings: "Settings", screentime: "ScreenTime", games: "Games", files: "Files"})[win.app] + ".qml" : ""
            onLoaded: { if (win.pending && item.openArg) item.openArg(win.pending); win.pending = "" }
        }
    }

    // the edge: a hairline all round
    Rectangle { anchors.fill: parent; radius: 30; color: "transparent"; border.width: 1; border.color: Theme.line2; antialiasing: true }

    // resizing from the edges and corners (Qt.TopEdge 1, Left 2, Right 4, Bottom 8)
    Repeater {
        model: [[2, 0, 30, 4, -60], [4, 1, 30, 4, -60], [8, 2, 0, -60, 4], [1, 3, 0, -60, 3], [10, 4, 0, 18, 18], [12, 5, 0, 18, 18]]
        MouseArea {
            readonly property int e: modelData[0]
            width: e === 2 || e === 4 ? 5 : e === 8 || e === 1 ? win.width - 60 : 18
            height: e === 2 || e === 4 ? win.height - 60 : e === 8 || e === 1 ? 4 : 18
            x: (e & 2) ? 0 : (e & 4) ? win.width - width : 30
            y: (e & 8) ? win.height - height : (e & 1) ? 0 : 30
            cursorShape: e === 2 || e === 4 ? Qt.SizeHorCursor : e === 8 || e === 1 ? Qt.SizeVerCursor : e === 10 ? Qt.SizeBDiagCursor : Qt.SizeFDiagCursor
            onPressed: sh.winResize(win.app, e)
        }
    }
}
