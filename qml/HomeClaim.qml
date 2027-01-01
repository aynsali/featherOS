// Everything that waits to be taken, under the profile: coins first, then each chest, then a parent's gift. One press
// takes one: the coins fly up to the profile, a chest opens right here on the home screen, a gift opens in Feather.
import QtQuick
import "."

HomePiece {
    id: hc
    readonly property int waiting: (S.ready || []).length
    readonly property var chests: S.chests || []
    readonly property int gifts: Theme.allowed("rewards") ? ((S.journey || {}).gifts || []).filter(function (g) { return !g.seen }).length : 0   // later, outside study mode
    readonly property string best: ["gem", "gold", "silver", "wood"].filter(function (t) { return hc.chests.some(function (c) { return c.tier === t }) })[0] || ""
    readonly property var next: chests.filter(function (c) { return c.tier === hc.best })[0] || null
    property alias button: take
    signal claim()
    signal openChest(var chest)
    // one press takes one thing: while the coins are still flying, a second click of a double click does nothing
    function take_() {
        if (rest.running) return
        rest.restart()
        if (waiting > 0) claim(); else if (next) openChest(next); else if (gifts) sh.open("rewards", "tokens")
    }
    Timer { id: rest; interval: 1200 }
    function some(n, one, many) { return n ? [n === 1 ? "a " + one : n + " " + many] : [] }
    readonly property var list: some(waiting, "reward", "rewards").concat(some(chests.length, "chest", "chests"), some(gifts, "gift", "gifts"))
    readonly property string what: list.length ? list[0].charAt(0).toUpperCase() + list[0].slice(1) : "All taken"
    says: waiting > 0 ? "Claim your coins" : next ? "Open your chest" : "Open the gift from your parent"
    onClicked: take_()
    Image {
        id: pic
        x: Math.round(14 * hc.u); anchors.verticalCenter: parent.verticalCenter; width: Math.round(50 * hc.u); height: width; sourceSize: Qt.size(width, width)
        source: hc.waiting || !hc.list.length ? Theme.img("coin", "g") : hc.best ? Theme.img("gchest", hc.best, "closed") : Theme.img("thing", "gift")
        scale: hc.waiting || !hc.list.length ? 0.8 : 1
    }
    Column {
        x: pic.x + pic.width + Math.round(10 * hc.u); anchors.verticalCenter: parent.verticalCenter; width: take.x - x - Math.round(8 * hc.u); spacing: 1
        Label { width: parent.width; elide: Text.ElideRight; size: 16 * hc.u; font.weight: Font.Bold; color: Theme.wText; text: hc.what; wrapMode: Text.NoWrap }
        Label { width: parent.width; elide: Text.ElideRight; size: 13 * hc.u; color: Theme.wText2; wrapMode: Text.NoWrap; text: hc.list.length > 1 ? "and " + hc.list.slice(1).join(", ") : hc.list.length ? "waiting for you" : "" }
    }
    GameButton {
        id: take
        opacity: hc.list.length ? 1 : 0       // the coins still fly from here when the last thing is taken
        meaning: "coin"; words: 16 * hc.u; label: hc.waiting ? "Claim" : "Open"
        anchors.right: parent.right; anchors.rightMargin: Math.round(14 * hc.u); anchors.verticalCenter: parent.verticalCenter
        implicitHeight: Math.round(46 * hc.u); implicitWidth: Math.round(104 * hc.u)
        onClicked: hc.take_()
    }
}
