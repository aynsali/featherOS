// Widget: level, coins, and the way to claim what has been earned.
import QtQuick
import "."

Card {
    id: lv
    height: body.height + 28
    Tap { anchors.fill: parent; ringRadius: 20; onClicked: sh.open("rewards") }
    Column {
        id: body
        x: 16; y: 14; width: parent.width - 32
        spacing: 10
        Row {
            spacing: 12
            Item {
                width: 44; height: 44
                Ring { width: 44; height: 44; radius_: 18; thick: 6; value: (S.xp - S.xp_from) / Math.max(1, S.xp_to - S.xp_from) }
                Label { anchors.centerIn: parent; text: S.level; size: 13; font.weight: Font.Bold }
            }
            Column {
                anchors.verticalCenter: parent.verticalCenter
                Label { text: "Level " + S.level; size: 14; font.weight: Font.Medium }
                Muted { text: Math.max(0, S.xp_to - S.xp) + " XP to go"; size: 11; wrapMode: Text.NoWrap }
            }
        }
        Price { cost: S.wallet; coinSize: 22; spacing: 14 }
        Cta { visible: S.ready.length > 0; label: "Claim your coins"; icon: "gift"; width: parent.width; onClicked: Theme.claim() }
    }
}
