import QtQuick
import QtQuick.Layouts
import "."

ColumnLayout {
    spacing: 14
    Label { text: "What your parent can see and do"; size: 22; tight: -0.025; font.weight: Font.DemiBold }
    Scroll {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Repeater {
            model: [["They can see", "Screen time used, minutes in each app, lessons and stars, battles, code trials, XP, coins, purchases and quests. Which sites and programs use the internet, every program that runs and for how long, and your files with what was done to them, on USB drives too."],
                    ["They cannot see", "What is on your screen, the keys you press, or what is inside encrypted pages and messages."],
                    ["They can do", "Lock or unlock, add time, set bedtime and allowed sites and apps, send you a message, give coins and quests, answer requests, restart or shut down."],
                    ["Rules now", Theme.hm(S.limit) + " today. " + (S.settings.bed_enabled ? "Bedtime " + S.settings.bed_on + " to " + S.settings.bed_off + ". " : "No bedtime. ")
                                  + "Sites: " + (S.settings.allowed_sites.join(", ") || "none") + ". Stopped apps: " + (S.settings.blocked.join(", ") || "none") + "."]]
            Card {
                width: parent.width
                height: body.height + 36
                Column {
                    id: body
                    x: 20; y: 18
                    width: parent.width - 40
                    spacing: 4
                    Label { text: modelData[0]; size: 16; font.weight: Font.DemiBold }
                    Muted { width: parent.width; text: modelData[1] }
                }
            }
        }
        Label { text: "Today and before"; size: 16; font.weight: Font.DemiBold }
        Repeater {
            model: S.events
            RowLayout {
                width: parent.width
                Label { Layout.fillWidth: true; text: modelData.text; wrapMode: Text.Wrap }
                Muted { text: Theme.ago(modelData.at); wrapMode: Text.NoWrap }
            }
        }
        Muted { visible: S.events.length === 0; text: "Nothing yet." }
    }
}
