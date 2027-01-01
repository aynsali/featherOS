// Quick settings: big tiles and two sliders, with Wi-Fi, Bluetooth, the computer and power one step inside.
import QtQuick
import "."

Rectangle {
    id: quick
    color: Theme.s1
    radius: 24
    property string page: M.qpage
    readonly property bool studying: !!S.study && S.study.on === true   // then only sound, brightness, power and lock
    readonly property int want: (page === "" ? main.height : sub.height) + 24
    onWantChanged: sh.panelSize("quick", want)
    Component.onCompleted: { sh.panelSize("quick", want); sound.load(); screen.load() }
    onStudyingChanged: if (studying && page !== "" && page !== "power") page = ""
    onPageChanged: {
        if (page === "wifi") wifi.load()
        else if (page === "bt") bt.load()
    }
    Connections { target: sh; function onKeyLevel(kind, level) { if (typeof level === "number") (kind === "sound" ? sound : screen).level = level } }

    component Tile: Tap {
        id: tile
        property string icon
        property string label
        property string hint
        property bool on: false
        property bool more: false
        signal opened()
        width: (quick.width - 32) / 2; height: 56; ringRadius: 28
        Rectangle {
            anchors.fill: parent
            radius: tile.pressed ? 14 : tile.on ? 18 : 28
            color: tile.on ? Theme.accent : Theme.s3
            Behavior on radius { NumberAnimation { duration: 120 } }
            Behavior on color { ColorAnimation { duration: 120 } }
            Rectangle { anchors.fill: parent; radius: parent.radius; color: tile.on ? Theme.accentText : Theme.text; opacity: tile.hovered ? 0.08 : 0 }
        }
        Gl { x: 18; anchors.verticalCenter: parent.verticalCenter; size: 18; name: tile.icon; color: tile.on ? Theme.accentText : Theme.text }
        Column {
            x: 46; width: parent.width - 46 - (tile.more ? 30 : 10)
            anchors.verticalCenter: parent.verticalCenter
            Label { width: parent.width; text: tile.label; size: 13; font.weight: Font.Medium; elide: Text.ElideRight; color: tile.on ? Theme.accentText : Theme.text }
            Label { width: parent.width; visible: !!tile.hint; text: tile.hint; size: 11; elide: Text.ElideRight; color: tile.on ? Theme.accentText : Theme.text2 }
        }
        Gl { visible: tile.more; anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter; size: 16; name: "chevr"; color: tile.on ? Theme.accentText : Theme.text2 }
        Tap { visible: tile.more; anchors.right: parent.right; width: 42; height: parent.height; onClicked: tile.opened() }
    }
    component Round: Tap {
        id: round
        property string icon
        property bool on: false
        width: 40; height: 40; ringRadius: 20
        Rectangle { anchors.fill: parent; radius: 20; color: round.on ? Theme.accent : round.hovered ? Theme.s3 : Theme.s2 }
        Gl { anchors.centerIn: parent; size: 17; name: round.icon; color: round.on ? Theme.accentText : Theme.text }
    }

    Column {
        id: main
        visible: quick.page === ""
        x: 12; y: 12
        width: quick.width - 24
        spacing: 10

        // what is playing
        Rectangle {
            visible: !!M.track && !quick.studying
            width: parent.width; height: 56; radius: 16; color: Theme.tonal
            Gl { x: 18; anchors.verticalCenter: parent.verticalCenter; size: 18; name: "audio"; color: Theme.tonalText }
            Label { x: 48; width: parent.width - 48 - 124; anchors.verticalCenter: parent.verticalCenter; text: M.track; size: 13; font.weight: Font.Medium; elide: Text.ElideRight; color: Theme.tonalText }
            Row {
                anchors.right: parent.right; anchors.rightMargin: 8; anchors.verticalCenter: parent.verticalCenter
                Round { icon: "prev"; onClicked: sh.musicStep(-1) }
                Round { icon: M.paused ? "play" : "pause"; on: true; onClicked: sh.musicToggle() }
                Round { icon: "next"; onClicked: sh.musicStep(1) }
            }
        }
        Grid {
            visible: !quick.studying
            columns: 2; spacing: 8
            Tile { icon: "wifi"; label: "Wi-Fi"; on: M.net === "wifi"; more: true; hint: M.net === "wifi" ? "Connected" : M.net === "wired" ? "Using a cable" : "Not connected"; onClicked: quick.page = "wifi"; onOpened: quick.page = "wifi" }
            Tile { icon: "bt"; label: "Bluetooth"; more: true; hint: "Devices"; onClicked: quick.page = "bt"; onOpened: quick.page = "bt" }
            Tile { icon: "moon"; label: "Dark theme"; on: S.mode !== "light"; onClicked: Theme.act("mode", {mode: S.mode === "light" ? "dark" : "light"}) }
            Tile { icon: "dnd"; label: "Do not disturb"; on: M.quiet; onClicked: sh.setQuiet(!M.quiet) }
            Tile { icon: "camera"; label: "Capture"; hint: "Print key"; onClicked: sh.shotStart() }
            Tile { icon: "screen"; label: "Full screen"; on: M.fsUser; hint: "Hide the shelf"; onClicked: sh.fullscreen() }
            Tile { icon: "cpu"; label: "This laptop"; more: true; hint: "How it is doing"; onClicked: quick.page = "laptop"; onOpened: quick.page = "laptop" }
            Tile { icon: "shield"; label: "Parent"; hint: S.parent_online === true ? "Watching now" : "What they see"; on: S.parent_online === true; onClicked: sh.open("parent") }
        }
        LevelSlide { id: sound; width: parent.width; kind: "sound" }
        LevelSlide { id: screen; width: parent.width; kind: "display" }
        Item {
            width: parent.width; height: 40
            Row {
                spacing: 8
                Round { icon: "power"; onClicked: quick.page = "power" }
                Round { icon: "lock"; onClicked: { sh.panelClose(); sh.breakStart() } }
            }
            Label {
                anchors.centerIn: parent
                visible: M.batt >= 0
                text: M.batt + "%" + (M.charging ? " · charging" : " battery")
                size: 12; color: Theme.text2
            }
            Round { anchors.right: parent.right; visible: !quick.studying; icon: "gear"; onClicked: sh.open("settings", "display") }
        }
    }

    Column {
        id: sub
        visible: quick.page !== ""
        x: 12; y: 12
        width: quick.width - 24
        spacing: 10
        Item {
            width: parent.width; height: 40
            Round { icon: "chevl"; onClicked: quick.page = "" }
            Label { x: 52; anchors.verticalCenter: parent.verticalCenter; text: ({wifi: "Wi-Fi", bt: "Bluetooth", laptop: "This laptop", power: "Power"})[quick.page] || ""; size: 16; font.weight: Font.Medium }
        }
        Scroll {
            visible: quick.page === "wifi" || quick.page === "bt"
            width: parent.width; height: 340
            WifiPanel { id: wifi; visible: quick.page === "wifi"; width: parent.width; limit: 30 }
            BtPanel { id: bt; visible: quick.page === "bt"; width: parent.width }
        }
        LaptopPane { visible: quick.page === "laptop"; width: parent.width; live: quick.page === "laptop" }
        PowerList { visible: quick.page === "power"; width: parent.width; onChosen: sh.panelClose() }
    }
}
