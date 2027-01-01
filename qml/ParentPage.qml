// What a parent can see and do, said plainly to the child, and what has happened lately.
import QtQuick
import "."

Item {
    id: page
    readonly property var cards: [
        ["eye", "#1a73e8", "They can see", "Screen time used, minutes in each app, lessons and stars, battles, code trials, XP, coins, purchases and quests. Which sites and programs use the internet, every program that runs and for how long, and your files with what was done to them, on USB drives too."],
        ["shield", "#0a7f54", "They cannot see", "What is on your screen, the keys you press, or what is inside encrypted pages and messages."],
        ["gear", "#b06000", "They can do", "Lock or unlock, add time, set bedtime and allowed sites and apps, send you a message, give coins and quests, answer requests, restart or shut down."],
        ["clock", "#c5221f", "Rules now", Theme.hm(S.limit) + " today, most " + Theme.hm(S.day_max) + ". " + (S.settings.bed_enabled ? "Bedtime " + S.settings.bed_on + " to " + S.settings.bed_off + ". " : "No bedtime. ")
            + "Sites: " + (S.settings.allowed_sites.join(", ") || "none") + ". Stopped apps: " + (S.settings.blocked.join(", ") || "none") + "."]]
    Scroll {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 14
        Label { text: "What your parent can see and do"; size: 24; tight: -0.03; font.weight: Font.DemiBold }
        // what is blocked at this moment, and why
        Repeater {
            model: S.blocks || []
            Rectangle {
                width: parent.width; height: what.height + 28; radius: 18; color: Theme.s2; border.width: 1; border.color: Theme.lesson
                Gl { x: 16; anchors.verticalCenter: parent.verticalCenter; size: 22; name: "lock"; color: Theme.lesson }
                Column {
                    id: what
                    x: 52; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 68; spacing: 2
                    Label { width: parent.width; wrapMode: Text.Wrap; text: modelData.name + " is blocked" + (modelData.reason ? ": " + modelData.reason : ""); font.weight: Font.DemiBold }
                    Muted { size: 12; text: "Since " + Theme.time(modelData.since) + (modelData.until ? " until " + Theme.time(modelData.until) : ", until your parent lifts it") }
                }
            }
        }
        Grid {
            id: grid
            width: parent.width
            columns: width > 620 ? 2 : 1
            spacing: 12
            Repeater {
                model: page.cards
                Rectangle {
                    width: (grid.width - (grid.columns - 1) * 12) / grid.columns
                    height: 176; radius: 22; color: Theme.s1; border.width: 1; border.color: Theme.line
                    Rectangle { x: 18; y: 18; width: 38; height: 38; radius: 14; color: modelData[1]; Gl { anchors.centerIn: parent; size: 20; name: modelData[0]; color: "#ffffff" } }
                    Label { x: 68; y: 27; text: modelData[2]; size: 16; font.weight: Font.DemiBold }
                    Muted { x: 18; y: 68; width: parent.width - 36; height: parent.height - y - 12; text: modelData[3]; elide: Text.ElideRight; size: 13; maximumLineCount: 5 }
                }
            }
        }
        Label { text: "Today and before"; size: 16; font.weight: Font.DemiBold }
        Rectangle {
            width: parent.width; height: history.height + 20; radius: 22; color: Theme.s1; border.width: 1; border.color: Theme.line
            Column {
                id: history
                x: 18; y: 10; width: parent.width - 36
                Repeater {
                    model: S.events
                    Item {
                        width: history.width; height: Math.max(34, line.height + 14)
                        Rectangle { y: 13; width: 7; height: 7; radius: 3.5; color: Theme.accent }
                        Label { id: line; x: 20; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 110; text: modelData.text; wrapMode: Text.Wrap; size: 13 }
                        Muted { anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; text: Theme.ago(modelData.at); wrapMode: Text.NoWrap; size: 12 }
                    }
                }
                Muted { visible: S.events.length === 0; text: "Nothing yet." }
            }
        }
    }
}
