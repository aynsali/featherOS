// The settings a child may change: a side list with search, and grouped cards on the right. Time limits, apps
// and the other rules stay on the parent's dashboard.
import QtQuick
import "."

Item {
    id: set
    property string page: "network"
    property var about: ({})
    readonly property var pages: [
        ["network", "wifi", "Network & internet", "wifi password connect"],
        ["bluetooth", "bt", "Bluetooth", "devices headphones mouse"],
        ["sound", "vol", "Sound", "volume speaker mute"],
        ["display", "sun", "Display", "brightness full screen pointer mouse cursor"],
        ["style", "palette", "Wallpaper & style", "theme dark light colour color background widget glass frosted"],
        ["power", "power", "Power & session", "sleep restart shut down log out break"],
        ["update", "refresh", "Updates", "version new software"],
        ["parent", "shield", "Parent controls", "screen time bedtime rules privacy recorded"],
        ["about", "info", "About this laptop", "version memory storage processor"]]
    readonly property var shown: pages.filter(function (p) { return !find.text || (p[2] + " " + p[3]).toLowerCase().indexOf(find.text.toLowerCase()) >= 0 })
    readonly property var current: pages.filter(function (p) { return p[0] === set.page })[0] || pages[0]

    function openArg(a) {
        var old = {wifi: "network", bt: "bluetooth", advanced: "about"}
        if (a === "plan") { page = "about"; plan.open = true; return }
        a = old[a] || a
        if (pages.some(function (p) { return p[0] === a })) page = a
    }
    function load() {
        if (page === "network") wifi.load()
        else if (page === "bluetooth") bt.load()
        else if (page === "sound") sound.load()
        else if (page === "display") bright.load()
        else if (page === "about") about = sh.laptop()
    }
    onPageChanged: { load(); body.contentY = 0; slideIn.go() }
    Component.onCompleted: load()

    Column {
        id: side
        x: 10; y: 6
        width: Math.min(230, Math.round(set.width * 0.3))
        spacing: 2
        Field { id: find; width: parent.width; implicitHeight: 40; icon: "search"; hint: "Search settings"; color: Theme.inset; onAccepted: if (set.shown.length) set.page = set.shown[0][0] }
        Item { width: 1; height: 8 }
        Repeater {
            model: set.shown
            NavItem {
                width: side.width
                icon: modelData[1]; label: modelData[2]
                on: set.page === modelData[0]
                count: modelData[0] === "update" && !!(S.update && S.update.ready && S.update.available) ? "New" : ""
                onClicked: set.page = modelData[0]
            }
        }
        Muted { visible: set.shown.length === 0; x: 14; text: "Nothing by that name."; size: 12 }
    }
    Pane {
        anchors.left: side.right; anchors.leftMargin: 10
        anchors.right: parent.right; anchors.rightMargin: 8
        anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.bottomMargin: 8
        title: set.current[2]

        Scroll {
            id: body
            anchors.fill: parent
            anchors.leftMargin: 20; anchors.rightMargin: 12; anchors.topMargin: 16; anchors.bottomMargin: 8
            spacing: 18

            Section {
                visible: set.page === "network"
                width: Math.min(620, body.width - 14)
                Item {
                    width: parent.width; height: wifi.height + 16
                    WifiPanel { id: wifi; x: 8; y: 8; width: parent.width - 16; limit: 30 }
                }
            }
            Section {
                visible: set.page === "bluetooth"
                width: Math.min(620, body.width - 14)
                Item {
                    width: parent.width; height: bt.height + 16
                    BtPanel { id: bt; x: 8; y: 8; width: parent.width - 16 }
                }
            }
            Section {
                visible: set.page === "sound"
                title: "Volume"
                width: Math.min(620, body.width - 14)
                Item {
                    width: parent.width; height: sound.height + 28
                    LevelSlide { id: sound; x: 16; y: 14; width: parent.width - 32; kind: "sound" }
                }
            }
            Section {
                visible: set.page === "display"
                title: "Brightness"
                width: Math.min(620, body.width - 14)
                Item {
                    width: parent.width; height: bright.height + 28
                    LevelSlide { id: bright; x: 16; y: 14; width: parent.width - 32; kind: "display" }
                }
            }
            Section {
                visible: set.page === "display"
                title: "Screen"
                width: Math.min(620, body.width - 14)
                SettingRow {
                    icon: "expand"; title: "Full screen"; sub: "Hide the shelf until the pointer touches the bottom edge. Super+F"
                    onClicked: sh.fullscreen()
                    Toggle { on: M.fsUser }
                }
                SettingRow {
                    icon: "mouse"; title: "Pointer size"; sub: "Bigger is easier to see. Used from your next log in"; last: true
                    Row {
                        spacing: 6
                        Repeater {
                            model: [[24, "Small"], [32, "Medium"], [48, "Large"]]
                            Cta { small: true; ghost: sh.pointer !== modelData[0]; label: modelData[1]; onClicked: sh.pointer = modelData[0] }
                        }
                    }
                }
            }
            Section {
                visible: set.page === "style"
                title: "Wallpaper"
                width: Math.min(700, body.width - 14)
                Item {
                    width: parent.width; height: walls.height + 24
                    Walls { id: walls; x: 12; y: 12; width: parent.width - 24; tall: Math.round((width - 32) / 5 * 0.66) }
                }
            }
            Section {
                visible: set.page === "style"
                title: "Home widgets"
                width: Math.min(700, body.width - 14)
                SettingRow {
                    icon: "palette"; title: "Widget style"; sub: S.widgets === "glass" ? "Your wallpaper shows softly behind each widget" : "Your wallpaper's colour, with the next lesson standing out"; last: true
                    Row {
                        spacing: 6
                        Repeater {
                            model: [["card", "Coloured"], ["glass", "Frosted glass"]]
                            Cta { small: true; ghost: (S.widgets || "card") !== modelData[0]; label: modelData[1]; onClicked: Theme.act("widgets", {style: modelData[0]}) }
                        }
                    }
                }
            }
            Section {
                visible: set.page === "style"
                title: "Learning and games theme"
                width: Math.min(700, body.width - 14)
                Item {
                    width: parent.width; height: themes.height + 24
                    PlayThemes { id: themes; x: 12; y: 12; width: parent.width - 24 }
                }
            }
            Section {
                visible: set.page === "style"
                title: "Colours"
                width: Math.min(700, body.width - 14)
                SettingRow {
                    icon: "moon"; title: "Dark theme"; sub: "The desktop takes its tint from the wallpaper"
                    onClicked: Theme.act("mode", {mode: Theme.light ? "dark" : "light"})
                    Toggle { on: !Theme.light }
                }
                SettingRow {
                    icon: "spark"; title: "Calmer effects"; sub: "No confetti, turning light or flying coins. Easier on a slow computer"
                    onClicked: Theme.act("calm", {on: !S.calm})
                    Toggle { on: !!S.calm }
                }
                SettingRow {
                    icon: "palette"; title: "Accent"; sub: S.accent ? "From the Fun Market" : "From the wallpaper"; last: true
                    Row {
                        spacing: 6
                        Repeater {
                            model: [Theme.accent, Theme.accentBox, Theme.sel, Theme.tonal, Theme.third]
                            Rectangle { width: 24; height: 24; radius: 12; color: modelData }
                        }
                    }
                }
            }
            Section {
                visible: set.page === "power"
                width: Math.min(620, body.width - 14)
                Repeater {
                    model: [["lock", "Take a break", "Lock the screen until you come back", "break"], ["moon", "Sleep", "Pause the laptop", "sleep"],
                        ["restart", "Restart", "", "reboot"], ["power", "Shut down", "", "off"], ["back", "Log out", "Go to the sign-in screen", "logout"]]
                    SettingRow {
                        icon: modelData[0]; title: modelData[1]; sub: modelData[2]; link: true; last: index === 4
                        onClicked: modelData[3] === "break" ? sh.breakStart() : modelData[3] === "logout" ? sh.logout() : Theme.act("power", {action: modelData[3]})
                    }
                }
            }
            UpdatePage { visible: set.page === "update"; width: Math.min(620, body.width - 14) }
            Section {
                visible: set.page === "parent"
                title: "Today"
                width: Math.min(620, body.width - 14)
                SettingRow {
                    icon: "clock"; title: Theme.hm(S.limit) + " of screen time today"
                    sub: (S.day_max > S.limit ? "Up to " + Theme.hm(S.day_max) + " with passes. " : "") + (S.settings && S.settings.bed_enabled ? "Bedtime " + S.settings.bed_on + " to " + S.settings.bed_off : "No bedtime set")
                }
                SettingRow {
                    icon: "cap"; title: "Study mode"; last: true
                    sub: !!S.study && S.study.on ? "On now" + (S.study.ends ? " until " + S.study.ends : "") + ". Only study apps open." : "Off"
                }
            }
            Section {
                visible: set.page === "parent"
                title: "What your parent can see and set"
                width: Math.min(620, body.width - 14)
                SettingRow { icon: "eye"; title: "Activity"; sub: "Sites and programs using the internet, what runs and for how long, your files" }
                SettingRow { icon: "shield"; title: "Rules"; sub: "Screen time, bedtime, which apps open, downloads, study times, curriculum" }
                SettingRow { icon: "camera"; title: "Screenshots"; sub: "Your parent can take a picture of this screen from their dashboard. You are told each time." }
                SettingRow { icon: "chart"; title: "What your parent sees today"; link: true; last: true; onClicked: sh.open("parent") }
            }
            Section {
                visible: set.page === "about"
                width: Math.min(620, body.width - 14)
                SettingRow { icon: "feather"; title: "Feather OS"; sub: set.about.system || ""; Muted { text: "Version " + ((S.update && S.update.current) || "") } }
                SettingRow { icon: "cpu"; title: "Processor in use"; Muted { text: Math.round(100 * (set.about.cpu || 0)) + " %" } }
                SettingRow { icon: "memory"; title: "Memory in use"; Muted { text: (set.about.mem || 0).toFixed(1) + " of " + (set.about.memTotal || 0).toFixed(1) + " GB" } }
                SettingRow { icon: "drive"; title: "Storage used"; last: true; Muted { text: Math.round(set.about.disk || 0) + " of " + Math.round(set.about.diskTotal || 0) + " GB" } }
            }
            Advanced { id: plan; visible: set.page === "about"; width: Math.min(620, body.width - 14) }
        }
    }
    Timer { interval: 3000; repeat: true; running: set.page === "about" && set.visible; onTriggered: set.about = sh.laptop() }
    Enter { id: slideIn; item: body; rise: 12; from: 1; time: 300 }
}
