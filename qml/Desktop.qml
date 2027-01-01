// The home screen: a few pieces on the wallpaper, with room between and around them.
// A boost or a gift takes a small piece's place; the change waits until nothing covers the screen and the pointer is at rest.
import QtQuick
import "."

Rectangle {
    id: desk
    color: Theme.frame

    // the old picture stays until the new one is ready, then they cross-fade
    Image { id: under; anchors.fill: parent }
    Image {
        id: over
        anchors.fill: parent
        source: width > 0 ? Theme.img("wall", S.wall, "0") + (Theme.light ? "/daylight" : "/shade") : ""
        sourceSize: Qt.size(width, height)
        onSourceChanged: { opacity = 0; fade.restart() }
        NumberAnimation { id: fade; target: over; property: "opacity"; from: 0; to: 1; duration: 300; onFinished: under.source = over.source }
    }

    Item {
        id: home
        anchors.fill: parent
        anchors.bottomMargin: M.fsUser ? 0 : 52

        readonly property var j: S.journey || ({})
        readonly property var want: ({boost: ((j.boost || {}).left || 0) > 0, gift: (j.gifts || []).some(function (g) { return !g.seen })})
        readonly property string wantKey: JSON.stringify(want)
        property var shown: ({boost: false, gift: false})
        property bool seen: false
        property real stirred: 0
        function settle() {
            if (JSON.stringify(shown) === wantKey) return
            if (seen && (M.front !== "" || M.panel !== "")) return             // covered
            if (seen && pointer.hovered && Date.now() - stirred < 4000) return  // about to press something
            shown = JSON.parse(wantKey)
        }
        onWantKeyChanged: if (!seen) settle()
        Timer { interval: 700; running: true; repeat: true; onTriggered: { home.settle(); if (S.journey) home.seen = true } }
        HoverHandler { id: pointer; onPointChanged: home.stirred = Date.now() }

        // drawn on a board of 1206 by 440, grown a little on a big screen: the rest of the room stays empty
        readonly property real grow: Math.max(0.82, Math.min(1.2, (width - 150) / 1206, (height - 120) / 440))
        readonly property real startX: Math.round((width - 1206 * grow) / 2)
        readonly property real startY: Math.round((height - 440 * grow) * 0.45)
        component Piece: Item {
            property var at: [0, 0, 0, 0]
            x: home.startX + Math.round(at[0] * home.grow); y: home.startY + Math.round(at[1] * home.grow)
            width: Math.round(at[2] * home.grow); height: Math.round(at[3] * home.grow)
        }

        Piece { at: [0, 0, 300, 440]; HomeLesson { anchors.fill: parent } }
        Piece { at: [328, 0, 520, 260]; HomeGrowth { anchors.fill: parent } }
        Piece { at: [328, 288, 340, 152]
            HomeQuests { anchors.fill: parent; visible: !home.shown.boost }
            HomeBoost { anchors.fill: parent; visible: home.shown.boost }
        }
        Piece { at: [696, 288, 152, 152]
            HomeStreak { anchors.fill: parent; visible: !home.shown.gift }
            HomeGift { anchors.fill: parent; visible: home.shown.gift }
        }
        Piece { at: [876, 0, 330, 260]; HomeProfile { anchors.fill: parent } }
        Piece { at: [876, 288, 152, 152]; HomeScreen { anchors.fill: parent } }
        Piece { at: [1050, 376, 156, 64]; HomePerf { anchors.fill: parent } }
    }
}
