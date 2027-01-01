// My tokens: today's limits, gifts waiting to be opened, and the screen minutes and game passes waiting to be used.
import QtQuick
import "."

Column {
    id: tk
    spacing: 12
    readonly property var j: S.journey || ({})
    readonly property var caps: j.caps || ({screen: 30, game: 30, screen_used: 0, game_used: 0, approval: false})
    property string asking: ""     // the token waiting for a yes
    property string opened: ""     // the gift just opened
    signal market()
    function name(t) { return t.kind === "game" ? "Game pass" : "Screen time" }

    Row {   // what has been used today, against the daily limits
        width: parent.width; spacing: 12
        Repeater {
            model: [{title: "Screen minutes today", used: tk.caps.screen_used, cap: tk.caps.screen, icon: "clock", tint: "#1f7a68"},
                    {title: "Game minutes today", used: tk.caps.game_used, cap: tk.caps.game, icon: "play-fill", tint: "#1462c2"}]
            Card {
                width: (tk.width - 12) / 2; height: 92; color: Theme.s3
                Rectangle {
                    x: 16; anchors.verticalCenter: parent.verticalCenter; width: 56; height: 56; radius: 18; color: modelData.tint
                    Gl { anchors.centerIn: parent; size: 28; name: modelData.icon; color: "#ffffff" }
                }
                Column {
                    x: 86; anchors.verticalCenter: parent.verticalCenter; width: parent.width - x - 18; spacing: 5
                    Muted { width: parent.width; text: modelData.title; size: 12; elide: Text.ElideRight }
                    Label { text: modelData.cap > 0 ? modelData.used + " of " + modelData.cap : "Turned off"; size: 22; font.weight: Font.Bold }
                    Bar { width: parent.width; implicitHeight: 7; radius: 3.5; value: modelData.used / Math.max(1, modelData.cap) }
                }
            }
        }
    }

    Repeater {
        model: (tk.j.gifts || []).filter(function (g) { return !g.seen || g.id === tk.opened })
        Card {
            id: gift
            width: tk.width; height: 92
            readonly property bool open: tk.opened === modelData.id
            color: open ? Reward.token.tint : Theme.s3
            Rectangle {
                id: box
                x: 16; anchors.verticalCenter: parent.verticalCenter; width: 66; height: 66; color: "transparent"
                Image { anchors.fill: parent; sourceSize: Qt.size(66, 66); source: Theme.img("prize", "gift", "0") }
                SequentialAnimation on rotation {
                    running: !gift.open && tk.visible; loops: 3
                    NumberAnimation { to: -12; duration: 90 } NumberAnimation { to: 12; duration: 120 } NumberAnimation { to: 0; duration: 90 }
                    PauseAnimation { duration: 800 }
                }
            }
            NumberAnimation { id: pop; target: box; property: "scale"; from: 0.3; to: 1; duration: 420; easing.type: Easing.OutBack }
            Column {
                x: 92; anchors.verticalCenter: parent.verticalCenter; width: parent.width - x - 140; spacing: 4
                Label { width: parent.width; text: gift.open ? modelData.what : "A gift from your parent"; size: 17; font.weight: Font.Bold; color: gift.open ? Reward.token.onTint : Theme.text; elide: Text.ElideRight }
                Label { width: parent.width; visible: gift.open && modelData.note !== ""; text: "“" + modelData.note + "”"; size: 13; color: Reward.token.onTint; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight }
            }
            Cta {
                anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter
                label: gift.open ? "Lovely" : "Open"; icon: gift.open ? "check" : "gift"
                onClicked: if (gift.open) tk.opened = ""; else { tk.opened = modelData.id; pop.start(); Theme.act("gift_open", {id: modelData.id}) }
            }
        }
    }

    Posters {
        id: book
        Repeater {
            model: tk.j.tokens || []
            Card {
                id: ticket
                width: book.cell; height: 236; color: Theme.s3
                readonly property bool game: modelData.kind === "game"
                readonly property int cap: game ? tk.caps.game : tk.caps.screen
                readonly property bool tooLong: modelData.minutes > cap
                readonly property bool asked: tk.asking === modelData.id
                Item {
                    x: 12; y: 12; width: parent.width - 24; height: 104
                    Image { anchors.fill: parent; source: width > 0 ? Theme.img("card", ticket.game ? "river" : "aurora", "18") : ""; sourceSize: Qt.size(width, height) }
                    Rectangle { anchors.fill: parent; radius: 18; color: "#000000"; opacity: 0.25 }
                    Column {
                        x: 14; anchors.verticalCenter: parent.verticalCenter
                        Label { text: modelData.minutes; size: 40; font.weight: Font.Bold; color: "#ffffff" }
                        Label { text: "minutes"; size: 12; color: "#e8ecff" }
                    }
                    Gl { anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; size: 44; name: ticket.game ? "play-fill" : "clock"; color: "#ffffff" }
                }
                Column {
                    x: 14; y: 124; width: parent.width - 28; spacing: 3
                    Label { width: parent.width; text: tk.name(modelData) + (modelData.gift ? " · a gift" : ""); size: 15; font.weight: Font.DemiBold; elide: Text.ElideRight }
                    Muted {
                        width: parent.width; size: 11; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight
                        text: ticket.asked ? (ticket.game ? "Minutes you do not play stay." : "For today only.")
                              : ticket.tooLong ? "Longer than the daily limit of " + ticket.cap + " minutes"
                              : modelData.until ? "Use by " + modelData.until : "No end date"
                    }
                }
                Cta {
                    x: 14; y: parent.height - height - 14
                    small: true
                    visible: !ticket.asked
                    enabled: modelData.state !== "asked" && !ticket.tooLong
                    label: modelData.state === "asked" ? "Waiting for parent" : "Use"
                    onClicked: tk.asking = modelData.id
                }
                Row {
                    x: 14; y: parent.height - height - 14; spacing: 6; visible: ticket.asked
                    Cta { small: true; ghost: true; label: "Keep"; onClicked: tk.asking = "" }
                    Cta { small: true; label: tk.caps.approval ? "Ask" : "Use now"; onClicked: { tk.asking = ""; Theme.act("token_use", {id: modelData.id}) } }
                }
            }
        }
        Card {   // the way to more
            width: book.cell; height: 236; color: Theme.s3
            Column {
                anchors.centerIn: parent; width: parent.width - 28; spacing: 10
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter; width: 64; height: 64; radius: 22; color: Theme.sel
                    Gl { anchors.centerIn: parent; size: 30; name: "gift"; color: Theme.text }
                }
                Label { width: parent.width; horizontalAlignment: Text.AlignHCenter; text: (tk.j.tokens || []).length === 0 ? "No tokens yet" : "Get another"; size: 15; font.weight: Font.DemiBold }
                Muted { width: parent.width; horizontalAlignment: Text.AlignHCenter; size: 11; wrapMode: Text.Wrap; text: "Trade the coins you earned for a pass." }
                Cta { anchors.horizontalCenter: parent.horizontalCenter; small: true; label: "Open the Market"; onClicked: tk.market() }
            }
        }
    }
    Muted { width: parent.width; wrapMode: Text.Wrap; size: 12; text: "Tokens do not work at bedtime, in study mode or while a parent has locked the computer." }
}
