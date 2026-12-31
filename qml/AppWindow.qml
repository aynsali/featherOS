import QtQuick
import "."

Rectangle {
    color: Theme.frame
    property string app
    property string pending
    function openArg(a) { if (page.item && page.item.openArg) page.item.openArg(a); else pending = a }
    Enter { item: page; rise: 42; from: 0.94; time: 550 }
    Loader {
        id: page
        anchors.fill: parent
        anchors.margins: ["academic", "ilm", "build"].indexOf(parent.app) >= 0 ? 0 : 20
        focus: true
        source: parent.app ? ({academic: "Academic", ilm: "Ilm", build: "Build", learn: "Learn", arena: "Arena", rewards: "Rewards", quran: "Quran", code: "Code", notes: "Notes", parent: "ParentPage", settings: "Settings", screentime: "ScreenTime", games: "Games", files: "Files"})[parent.app] + ".qml" : ""
        onLoaded: { if (parent.pending && item.openArg) item.openArg(parent.pending); parent.pending = "" }
    }
}
