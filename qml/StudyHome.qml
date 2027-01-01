// The home screen in study mode: the next lesson and the study apps on a quiet wallpaper. Rewards already earned can
// still be taken here, chests too; nothing leads to the Feather app or the Market.
import QtQuick
import "."

Item {
    id: quiet
    property var held: null          // the totals to go on showing while a chest is being opened
    property alias purse: purse
    property alias button: claim.button
    property bool claimShown: false
    signal claim_()
    signal openChest(var chest)

    readonly property var next: Theme.nextLesson("")
    readonly property var apps: (S.apps_on ? Object.keys(Theme.apps).filter(Theme.allowed) : [])
        .map(function (k) { return {id: k, name: Theme.apps[k][0], desktop: false} })
        .concat(S.apps_on ? sh.appList() : [])
    function study() { next ? sh.open("learn", next.id) : sh.open("learn") }

    Rectangle { anchors.fill: parent; color: "#000000"; opacity: Theme.light ? 0.28 : 0.4 }

    Column {
        anchors.centerIn: parent
        width: Math.min(700, parent.width - 48)
        spacing: 18

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 8
            Gl { anchors.verticalCenter: parent.verticalCenter; size: 18; name: "cap"; color: "#ffffff" }
            Label { text: "Study mode" + (S.study && S.study.ends ? " until " + S.study.ends : ""); size: 16; font.weight: Font.Medium; color: "#ffffff" }
        }

        Rectangle {
            width: parent.width; height: 132; radius: 28; color: Theme.wCard
            Tap { anchors.fill: parent; ringRadius: 28; Accessible.name: quiet.next ? "Start " + quiet.next.title : "Lessons"; onClicked: quiet.study() }
            Rectangle {
                id: disc
                x: 24; anchors.verticalCenter: parent.verticalCenter; width: 72; height: 72; radius: 24; color: Theme.tonal
                Gl { anchors.centerIn: parent; size: 32; name: "cap"; color: Theme.tonalText }
            }
            Column {
                x: disc.x + disc.width + 20; anchors.verticalCenter: parent.verticalCenter
                width: go.x - x - 16; spacing: 3
                Label { text: quiet.next ? "Next lesson" : "Lessons"; size: 13; color: Theme.wText2 }
                Label { width: parent.width; text: quiet.next ? quiet.next.title : "No lesson is waiting"; size: 22; font.weight: Font.Bold; color: Theme.wText; elide: Text.ElideRight; wrapMode: Text.NoWrap }
                Label { width: parent.width; visible: !!text; text: quiet.next ? quiet.next.subject || "" : ""; size: 13; color: Theme.wText2; elide: Text.ElideRight; wrapMode: Text.NoWrap }
            }
            Cta { id: go; anchors.right: parent.right; anchors.rightMargin: 24; anchors.verticalCenter: parent.verticalCenter; label: quiet.next ? "Start" : "Open"; onClicked: quiet.study() }
        }

        Flow {
            id: row
            // centred: as wide as its apps, up to the column
            readonly property int fit: Math.max(1, Math.floor((parent.width + spacing) / (cell + spacing)))
            readonly property int across: Math.max(1, Math.min(fit, quiet.apps.length <= fit ? quiet.apps.length : Math.ceil(quiet.apps.length / 2)))   // two even rows
            readonly property int cell: 92
            anchors.horizontalCenter: parent.horizontalCenter
            width: across * cell + (across - 1) * spacing
            spacing: 8
            Repeater {
                model: quiet.apps
                Tap {
                    width: row.cell; height: 92; ringRadius: 20
                    Accessible.role: Accessible.Button
                    Accessible.name: modelData.name
                    onClicked: modelData.desktop ? sh.launch(modelData.id) : sh.open(modelData.id)
                    Rectangle { anchors.fill: parent; radius: 20; color: "#ffffff"; opacity: parent.pressed ? 0.18 : parent.hovered ? 0.1 : 0 }
                    Art { anchors.horizontalCenter: parent.horizontalCenter; y: 12; size: 46; source: Theme.img("app", modelData.id) }
                    Label { anchors.horizontalCenter: parent.horizontalCenter; y: 66; width: parent.width - 6; horizontalAlignment: Text.AlignHCenter; text: modelData.name; size: 12; color: "#ffffff"; elide: Text.ElideRight; wrapMode: Text.NoWrap }
                }
            }
        }

        Item {   // what waits to be taken, with the totals the coins fly to
            anchors.horizontalCenter: parent.horizontalCenter
            width: 344; height: 118
            visible: quiet.claimShown
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 12
                Repeater {
                    id: purse
                    model: ["g", "s", "b"]
                    CoinCounter { kind: modelData; value: (quiet.held || S.wallet || {})[modelData] || 0; anchors.verticalCenter: parent.verticalCenter }
                }
            }
            Item {   // the board the piece stands on: it places itself from these
                id: stand
                y: 46; width: 344; height: 72
                property int left0: 0
                property int top0: 0
                property real u: 1
                HomeClaim {
                    id: claim
                    at: [0, 0, 344, 72]
                    onClaim: quiet.claim_()
                    onOpenChest: function (c) { quiet.openChest(c) }
                }
            }
        }
    }
}
