// Notifications, with a quiet switch that keeps them off the closed island.
import QtQuick
import "."

Box {
    id: alerts
    readonly property var list: (S.messages || []).slice(0, 20)
    readonly property int shown: Math.min(4, list.length + (S.ready.length ? 1 : 0))
    implicitHeight: 52 + Math.max(1, shown) * 48

    Tap {
        x: 0; y: -4; width: q.width + 32; height: 28; ringRadius: 14
        onClicked: sh.setQuiet(!M.quiet)
        Rectangle { anchors.fill: parent; anchors.leftMargin: -6; radius: 14; color: parent.hovered ? Theme.line : "transparent" }
        Gl { anchors.verticalCenter: parent.verticalCenter; size: 14; name: "bell"; color: M.quiet ? Theme.accent : Theme.text2 }
        Label { id: q; x: 24; anchors.verticalCenter: parent.verticalCenter; text: M.quiet ? "Quiet on" : "Quiet off"; size: 12.5; font.weight: Font.DemiBold; color: M.quiet ? Theme.accent : Theme.text2 }
    }
    Tap {
        visible: alerts.list.length > 0
        anchors.right: parent.right; y: -4; width: c.width + 16; height: 28; ringRadius: 14
        onClicked: Theme.act("clear_messages", {})
        Rectangle { anchors.fill: parent; radius: 14; color: parent.hovered ? Theme.line : "transparent" }
        Label { id: c; anchors.centerIn: parent; text: "Clear all"; size: 12.5; font.weight: Font.DemiBold; color: Theme.text2 }
    }
    Scroll {
        y: 28
        width: parent.width
        height: parent.height - y
        Column {
            width: parent.width
            spacing: 4
            Item {
                visible: S.ready.length > 0
                width: parent.width; height: 44
                Coin { x: 3; anchors.verticalCenter: parent.verticalCenter; kind: "g"; size: 28 }
                Label { x: 44; anchors.verticalCenter: parent.verticalCenter; text: "Reward ready"; size: 13; font.weight: Font.DemiBold }
                Cta { small: true; label: "Claim"; anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; onClicked: Theme.claim() }
            }
            Repeater {
                model: alerts.list
                Item {
                    width: parent.width; height: 44
                    Rectangle { y: 6; width: 32; height: 32; radius: 11; color: Theme.s2; Gl { anchors.centerIn: parent; size: 15; name: modelData.kind === "parent" ? "shield" : "bell" } }
                    Column {
                        x: 44; width: parent.width - 140; anchors.verticalCenter: parent.verticalCenter
                        Label { width: parent.width; text: modelData.text; size: 13; font.weight: Font.DemiBold; elide: Text.ElideRight }
                        Muted { text: modelData.kind === "parent" ? "From your parent" : "Feather"; size: 11.5 }
                    }
                    Muted { anchors.right: x_.left; anchors.rightMargin: 8; anchors.verticalCenter: parent.verticalCenter; text: Theme.ago(modelData.at); size: 11.5; color: Theme.text3; wrapMode: Text.NoWrap }
                    Tap {
                        id: x_
                        anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; width: 26; height: 26; ringRadius: 13
                        onClicked: Theme.act("clear_messages", {id: modelData.id})
                        Rectangle { anchors.fill: parent; radius: 13; color: parent.hovered ? Theme.s2 : "transparent" }
                        Gl { anchors.centerIn: parent; size: 11; name: "x"; color: Theme.text2 }
                    }
                }
            }
            Muted { visible: alerts.list.length === 0 && !S.ready.length; height: 44; verticalAlignment: Text.AlignVCenter; x: 4; text: "No notifications." }
        }
    }
}
