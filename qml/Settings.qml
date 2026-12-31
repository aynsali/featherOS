// The settings a child may change. Time limits, blocked apps and the rest of the rules stay on the parent's dashboard.
import QtQuick
import QtQuick.Layouts
import "."

RowLayout {
    id: set
    spacing: 18
    property string page: "wifi"
    readonly property var pages: [["wifi", "wifi", "Wi-Fi", "#0a84ff"], ["bt", "bt", "Bluetooth", "#0a84ff"], ["sound", "vol", "Sound", "#ff2d55"], ["display", "sliders", "Display", "#5856d6"], ["power", "power", "Power", "#8e8e93"], ["update", "restart", "Update", "#ff9500"], ["parent", "shield", "Parent controls", "#34a853"], ["advanced", "sliders", "Advanced", "#636366"]]
    function openArg(a) {
        if (a === "plan") { page = "advanced"; advanced.show() }
        else if (pages.some(function (p) { return p[0] === a })) page = a
    }
    function load() {
        if (page === "wifi") wifi.load()
        else if (page === "bt") bt.load()
        else if (page === "sound") sound.load()
        else if (page === "display") bright.load()
    }
    onPageChanged: { load(); slideIn.go() }
    Component.onCompleted: load()

    Column {
        Layout.preferredWidth: 196
        Layout.alignment: Qt.AlignTop
        spacing: 6
        Label { text: "Settings"; size: 22; tight: -0.025; font.weight: Font.DemiBold; bottomPadding: 8 }
        Group {
            width: 196
            fill: Theme.s1
            Repeater {
                model: set.pages
                Cell {
                    width: 196
                    icon: modelData[1]; tile: modelData[3]; title: modelData[2]
                    selected: set.page === modelData[0]; last: index === set.pages.length - 1
                    value: modelData[0] === "update" && !!(S.update && S.update.ready && S.update.available) ? "1" : ""
                    onClicked: set.page = modelData[0]
                }
            }
        }
    }
    Scroll {
        id: body
        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: 12
        Label { text: set.pages.filter(function (p) { return p[0] === set.page })[0][2]; size: 18; font.weight: Font.DemiBold }
        WifiPanel { id: wifi; visible: set.page === "wifi"; width: parent.width; limit: 30 }
        BtPanel { id: bt; visible: set.page === "bt"; width: parent.width }
        LevelSlide { id: sound; visible: set.page === "sound"; width: parent.width; kind: "sound" }
        Muted { visible: set.page === "display"; text: "Brightness" }
        LevelSlide { id: bright; visible: set.page === "display"; width: parent.width; kind: "display" }
        Muted { visible: set.page === "display"; text: "Wallpaper" }
        Walls { visible: set.page === "display"; width: parent.width; tall: Math.round((width - 24) / 4 * 0.6) }
        DarkSwitch { visible: set.page === "display"; width: parent.width }
        FullScreenSwitch { visible: set.page === "display"; width: parent.width }
        PowerList { visible: set.page === "power"; width: parent.width }
        UpdatePage { visible: set.page === "update"; width: parent.width }
        Advanced { id: advanced; visible: set.page === "advanced"; width: parent.width }
        Muted { visible: set.page === "parent"; width: parent.width; text: "This computer records which sites and programs use the internet, what runs and for how long, and what happens to your files, for your parent." }
        Muted { visible: set.page === "parent"; width: parent.width; text: "Screen time, bedtime, stopped apps, allowed sites, subjects and exams are set by your parent on their dashboard, with their password. They cannot be changed on this computer." }
        ListItem {
            visible: set.page === "parent"
            width: parent.width; enabled: false
            icon: "clock"; title: Theme.hm(S.limit) + " of screen time today"
            sub: S.settings && S.settings.bed_enabled ? "Bedtime " + S.settings.bed_on + " to " + S.settings.bed_off : "No bedtime set"
        }
        Cta { visible: set.page === "parent"; small: true; label: "What your parent can see"; onClicked: sh.open("parent") }
    }
    Enter { id: slideIn; item: body; rise: 16; from: 1; time: 400 }
}
