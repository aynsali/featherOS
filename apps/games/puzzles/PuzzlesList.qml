// The front page: today's three puzzles as large pictures, with how each one stands, and the last seven days.
import QtQuick
import FeatherUI 1.0

Flickable {
    id: list
    property var game: null
    readonly property bool side: width < 760                     // a narrow window: one under the other
    readonly property real room: Math.min(1280, width - 56)
    readonly property bool lately: days.some(function (d) { return d.any })
    readonly property var days: {
        var out = [], log = game.log, now = game.day ? new Date(game.day + "T12:00:00") : new Date()
        for (var back = 6; back >= 0; back--) {
            var d = new Date(now.getTime() - back * 86400000), key = d.toISOString().slice(0, 10), got = {}, any = false
            game.kinds.forEach(function (k) {
                got[k.id] = !!(log[k.id] && log[k.id].days && log[k.id].days.indexOf(key) >= 0) || (back === 0 && game.solved[k.id] !== undefined)
                any = any || got[k.id]
            })
            out.push({name: back === 0 ? "Today" : Qt.locale("en_GB").dayName(d.getDay(), Locale.ShortFormat), got: got, any: any})
        }
        return out
    }
    contentHeight: all.y + all.height + 22
    clip: true
    boundsBehavior: Flickable.StopAtBounds

    component Chip: Rectangle {
        property string icon
        property string words
        property color tone: Theme.text
        width: inside.width + 30; height: 38; radius: 19; color: Theme.s2
        Row {
            id: inside
            anchors.centerIn: parent; spacing: 8
            Gl { anchors.verticalCenter: parent.verticalCenter; size: 17; name: icon; color: tone }
            Label { anchors.verticalCenter: parent.verticalCenter; text: words; size: 13; font.weight: Font.DemiBold }
        }
    }

    Column {
        id: all
        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.max(18, Math.min((list.height - height) * 0.4, 150))
        width: list.room
        spacing: 16

        Item {
            width: parent.width; height: 52
            Label { id: title; text: "Today's puzzles"; size: 26; font.weight: Font.Bold; tight: -0.01 }
            Muted {
                y: 33; width: parent.width - left.width - 16; elide: Text.ElideRight; wrapMode: Text.NoWrap; size: 13.5
                text: list.game.solvedToday === 3 ? "All three solved. New ones come tomorrow." : "Three new ones every day. Each pays XP and coins once."
            }
            Chip {
                id: left
                anchors.right: parent.right; y: 4
                icon: "clock"; tone: Reward.token.bar
                words: list.game.allowed ? Math.ceil(list.game.host.gameLeft / 60) + " min of game time" : list.game.host.gameOver ? "No game time" : "No game time left"
            }
        }

        // no time: say it once, with the way to get some
        Rectangle {
            visible: !list.game.allowed
            width: parent.width; height: 68; radius: 22; color: Theme.s2
            Label { x: 22; y: 14; text: (list.game.host && list.game.host.gameOver) || "You can look, but playing needs game time"; size: 15; font.weight: Font.DemiBold }
            Muted { x: 22; y: 37; text: "Boards you started are kept until the end of the day."; size: 13 }
            Cta {
                anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter
                visible: typeof sh !== "undefined" && Theme.allowed("rewards") && !(list.game.host && list.game.host.gameOver); ghost: true; label: "Use a game pass"; onClicked: sh.open("rewards")
            }
        }

        Grid {
            columns: list.side ? 1 : 3
            spacing: 18
            Repeater {
                model: list.game.kinds
                Item {
                    id: card
                    required property var modelData
                    readonly property string id: modelData.id
                    readonly property var took: list.game.solved[id]
                    readonly property bool done: took !== undefined
                    readonly property string kept: list.visible && list.game.stamp >= 0 ? list.game.keptOf(id) : ""
                    readonly property int run: list.game.runOf(id)
                    readonly property int best: list.game.bestOf(id)
                    readonly property bool can: list.game.allowed || done
                    readonly property real pw: list.side ? 224 : width - 16
                    width: list.side ? list.room : (list.room - 36) / 3
                    height: list.side ? 152 : picture.height + 198
                    opacity: can ? 1 : 0.6

                    Rectangle { anchors.fill: parent; radius: 28; color: over.containsMouse && card.can ? Theme.s3 : Theme.s2 }
                    MouseArea {
                        id: over
                        anchors.fill: parent; hoverEnabled: true
                        cursorShape: card.can ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: if (card.can) list.game.start(card.id)
                    }
                    Image {
                        id: picture
                        x: 8; y: 8; width: Math.round(card.pw); height: Math.round(width * 200 / 330)
                        sourceSize: Qt.size(width, height)
                        source: "art/scene-" + card.id + ".png"
                    }
                    // the logo sits on the picture's lower edge
                    Rectangle {
                        id: badge
                        x: list.side ? picture.x + picture.width - 30 : 22
                        y: list.side ? 64 : picture.y + picture.height - 30
                        width: 60; height: 60; radius: 30; color: over.containsMouse && card.can ? Theme.s3 : Theme.s2
                        Rectangle { anchors.centerIn: parent; width: 52; height: 52; radius: 26; color: "#ffffff" }
                        PuzzlePic { anchors.centerIn: parent; size: 50; name: "logo-" + card.id }
                    }
                    Row {   // solved: a green seal on the picture
                        visible: card.done && !list.side
                        anchors.right: picture.right; anchors.rightMargin: 12; y: picture.y + 12
                        Rectangle {
                            width: sealed.width + 24; height: 34; radius: 17; color: Reward.done.fill
                            Row {
                                id: sealed
                                anchors.centerIn: parent; spacing: 7
                                Gl { anchors.verticalCenter: parent.verticalCenter; size: 16; name: "check"; color: Reward.done.onFill }
                                Label { anchors.verticalCenter: parent.verticalCenter; text: list.game.clock(card.took || 0); size: 14; font.weight: Font.Bold; color: Reward.done.onFill }
                            }
                        }
                    }
                    Item {
                        x: list.side ? badge.x + 76 : 20
                        y: list.side ? 18 : picture.y + picture.height + 34
                        width: card.width - x - 20; height: card.height - y - 18
                        Label { id: name; text: card.modelData.title; size: 20; font.weight: Font.Bold }
                        Muted { id: rule; y: 28; width: parent.width; text: card.modelData.short; size: 13.5; wrapMode: Text.NoWrap; elide: Text.ElideRight }
                        Row {   // how it goes: days in a row and the best time, only once there are any
                            y: 54; spacing: 16
                            visible: !list.side || card.run > 0
                            Row {
                                visible: card.run > 0; spacing: 5
                                Image { anchors.verticalCenter: parent.verticalCenter; width: 18; height: 20; sourceSize: Qt.size(18, 20); source: Theme.img("flame", "1", "all") }
                                Label { anchors.verticalCenter: parent.verticalCenter; text: card.run === 1 ? "1 day" : card.run + " days in a row"; size: 13; font.weight: Font.DemiBold; color: Reward.streak.bar }
                            }
                            Row {
                                visible: card.best > 0; spacing: 5
                                Gl { anchors.verticalCenter: parent.verticalCenter; size: 16; name: "trophy"; color: Theme.text2 }
                                Label { anchors.verticalCenter: parent.verticalCenter; text: "Best " + list.game.clock(card.best); size: 13; color: Theme.text2 }
                            }
                            Label { visible: card.run < 1 && card.best < 1; text: "Not solved yet"; size: 13; color: Theme.text2 }
                        }
                        GameButton {
                            visible: !card.done && !list.side
                            anchors.bottom: parent.bottom; width: parent.width; implicitHeight: 50
                            enabled: card.can
                            meaning: "xp"; icon: "play"
                            label: card.kept ? "Carry on" : "Play"
                            onClicked: list.game.start(card.id)
                        }
                        Cta {
                            visible: card.done && !list.side
                            anchors.bottom: parent.bottom; anchors.bottomMargin: 3; width: parent.width
                            ghost: true; label: "See the board"
                            onClicked: list.game.start(card.id)
                        }
                        Cta {
                            visible: list.side
                            anchors.bottom: parent.bottom; small: true
                            enabled: card.can; ghost: card.done
                            icon: card.done ? "" : "play"
                            label: card.done ? "Solved in " + list.game.clock(card.took || 0) : card.kept ? "Carry on" : "Play"
                            onClicked: list.game.start(card.id)
                        }
                    }
                }
            }
        }

        // the last seven days, a small logo for each puzzle solved
        Rectangle {
            visible: list.lately && !list.side
            width: parent.width; height: 74; radius: 24; color: Theme.s2
            Label { x: 22; anchors.verticalCenter: parent.verticalCenter; text: "Last seven days"; size: 14; font.weight: Font.DemiBold }
            Row {
                anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter
                Repeater {
                    model: list.days
                    Item {
                        required property var modelData
                        width: Math.min(116, (list.room - 190) / 7); height: 56
                        Row {
                            anchors.horizontalCenter: parent.horizontalCenter; y: 5; spacing: 3
                            Repeater {
                                model: list.game.kinds
                                Item {
                                    required property var modelData
                                    readonly property bool got: !!parent.parent.modelData.got[modelData.id]
                                    width: 24; height: 24
                                    Rectangle { anchors.fill: parent; radius: 12; color: parent.got ? "#ffffff" : Theme.s3 }
                                    PuzzlePic { visible: parent.got; anchors.centerIn: parent; size: 23; name: "logo-" + parent.modelData.id }
                                }
                            }
                        }
                        Label { y: 35; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: parent.modelData.name; size: 12; color: parent.modelData.name === "Today" ? Theme.text : Theme.text2; font.weight: parent.modelData.name === "Today" ? Font.DemiBold : Font.Normal }
                    }
                }
            }
        }
    }
}
