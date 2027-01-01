// The home screen: five pieces on the wallpaper, with room around them. The large one follows the day; its changes
// and the claim piece wait until nothing covers the screen and the pointer is at rest.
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
        property bool seen: false
        property real stirred: 0
        property bool restless: false   // the pointer moved in the last seconds
        // the claim piece appears like the others, but leaves by itself once the coins have landed
        readonly property bool studying: !!S.study && S.study.on === true
        readonly property bool claimWants: (S.ready || []).length > 0 || (S.chests || []).length > 0 || (!studying && (j.gifts || []).some(function (g) { return !g.seen }))
        property bool claimShown: false
        property var opened: null      // the chest being opened on this screen
        function settleClaim() {
            if (claimWants && !claimShown) {
                if (seen && (M.front !== "" || M.panel !== "")) return
                if (seen && pointer.hovered && Date.now() - stirred < 4000) return
                claimShown = true
            } else if (!claimWants && claimShown && !landing.running && !opened) claimShown = false
        }
        onClaimWantsChanged: { if (!seen) settleClaim(); else if (!claimWants) landing.restart() }
        Timer { id: landing; interval: 1900; onTriggered: home.settleClaim() }
        function openChest(chest) {
            if (opened) return
            opened = chest
            profile.held = quiet.held = JSON.parse(JSON.stringify(S.wallet || {}))
            Theme.act("chest_open", {id: chest.id}, function (got) {
                var list = [], names = {g: "gold coins", s: "silver coins", b: "bronze coins"}
                for (var k of ["g", "s", "b"]) if (got.c[k]) list.push({icon: "coin", meaning: "coin", kind: k, text: names[k], n: got.c[k]})
                if (got.xp) list.push({icon: "star", meaning: "xp", text: "XP", n: got.xp})
                if (got.pass) list.push({icon: "gift", meaning: "token", text: got.pass + " minute game pass", n: 1})
                opened = got
                scene.tier = got.tier
                scene.title = {wood: "Wooden chest", silver: "Silver chest", gold: "Gold chest", gem: "Gem chest"}[got.tier]
                scene.why = got.why
                scene.rewards = list
                scene.open()
            }, function () { home.opened = null; profile.held = quiet.held = null })
        }
        function chestDone() {
            var got = opened ? opened.c : null
            opened = null
            profile.held = quiet.held = null
            if (got) burst.send(studying ? quiet.button : claim, studying ? quiet.purse : profile.purse, got)
            landing.restart()
        }
        Timer { interval: 700; running: true; repeat: true; onTriggered: { home.restless = Date.now() - home.stirred < 4000; home.settleClaim(); if (S.journey) home.seen = true } }
        HoverHandler {
            id: pointer
            property point was
            onPointChanged: {     // also said when the screen under a still pointer changes: only a real move counts
                var at = point.scenePosition
                if (at.x === was.x && at.y === was.y) return
                was = Qt.point(at.x, at.y); home.stirred = Date.now(); home.restless = true
            }
        }

        // One large piece that follows the day, with four small ones on its edges, on a board of 1060 by 428. On a
        // usual laptop (1366 wide) it stands as drawn; it grows on a big screen and shrinks a little on a small one.
        // The rest of the room stays empty.
        StudyHome {
            id: quiet
            anchors.fill: parent
            visible: home.studying
            claimShown: home.claimShown
            onClaim_: burst.claim(button, purse)
            onOpenChest: function (c) { home.openChest(c) }
        }

        Item {
            id: board
            visible: !home.studying
            anchors.fill: parent
            readonly property real u: Math.max(0.8, Math.min(Math.max(Math.min(1, (width - 64) / 1060), Math.min(1.35, (width - 306) / 1060)), (height - 72) / 428))
            readonly property int left0: Math.round((width - 1060 * u) / 2)
            readonly property int top0: Math.round((height - 428 * u) / 2)
            HomeNow { id: now; at: [0, 0, 700, 320]; busy: pointer.hovered && home.restless }
            HomeProfile { id: profile; at: [716, 0, 344, home.claimShown ? 232 : 320] }
            HomeClaim { id: claim; at: [716, 248, 344, 72]; visible: home.claimShown; onClaim: burst.claim(button, profile.purse); onOpenChest: function (c) { home.openChest(c) } }
            HomeToday { at: [0, 336, 700, 92]; boosts: now.kind !== "boost" }
            HomeGrowth { at: [716, 336, 344, 92] }
        }

        Item {   // the chest, over the home screen
            anchors.fill: parent; z: 50
            visible: !!home.opened && !!home.opened.c
            MouseArea { anchors.fill: parent }
            Rectangle { anchors.fill: parent; color: Reward.surface.bg; opacity: 0.97 }
            ChestOpening {
                id: scene
                width: 900; height: 660; anchors.centerIn: parent
                scale: Math.min(1, parent.width / width, parent.height / height)
                onCollected: home.chestDone()
            }
        }
        CoinBurst { id: burst }
    }
}
