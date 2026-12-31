// Settings, Advanced. The Plan lists what is meant to come later; it is kept in data/plan.json.
import QtQuick
import "."

Column {
    id: adv
    property bool plan: false
    property var items: []
    spacing: 12
    function show() {
        sh.call("sys.plan", {}, function (ok, data) { if (ok) adv.items = data })
        adv.plan = true
        slide.go()
    }
    Group {
        visible: !adv.plan
        width: parent.width
        Cell { width: parent.width; icon: "spark"; tile: "#5856d6"; title: "Plan"; sub: "What is coming to Feather"; chevron: true; last: true; onClicked: adv.show() }
    }
    Column {
        id: list
        visible: adv.plan
        width: parent.width
        spacing: 12
        Tap {
            width: back.implicitWidth + 24; height: 30
            onClicked: adv.plan = false
            Rectangle { anchors.fill: parent; radius: 15; color: parent.hovered ? Theme.line : Theme.s1 }
            Label { id: back; anchors.centerIn: parent; text: "‹ Advanced"; size: 13; color: Theme.accent; font.weight: Font.DemiBold }
        }
        Label { text: "Plan"; size: 16; font.weight: Font.DemiBold }
        Muted { width: parent.width; text: "Ideas for later. They are not part of Feather yet." }
        Group {
            width: parent.width
            Repeater {
                model: adv.items
                Item {
                    width: list.width
                    height: words.height + 24
                    Column {
                        id: words
                        x: 16; y: 12
                        width: parent.width - 108
                        spacing: 2
                        Label { width: parent.width; text: modelData.title; size: 14; font.weight: Font.DemiBold; wrapMode: Text.Wrap }
                        Muted { width: parent.width; text: modelData.note; size: 12 }
                    }
                    Rectangle {
                        anchors.right: parent.right; anchors.rightMargin: 14
                        anchors.verticalCenter: parent.verticalCenter
                        width: state_.implicitWidth + 20; height: 24; radius: 12
                        color: Theme.tint(Theme.accent, Theme.light ? 0.14 : 0.2)
                        Label { id: state_; anchors.centerIn: parent; text: modelData.state; size: 11; color: Theme.text; font.weight: Font.DemiBold }
                    }
                    Rectangle { visible: index < adv.items.length - 1; x: 16; anchors.bottom: parent.bottom; width: parent.width - 16; height: 1; color: Theme.line }
                }
            }
        }
    }
    Enter { id: slide; item: list; rise: 16; from: 1; time: 400 }
}
