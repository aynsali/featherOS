// Settings > Update: what is installed, what is waiting, and one button. Where it comes from is the parent's setup.
import QtQuick
import "."

Column {
    id: page
    spacing: 12
    readonly property var u: S.update || ({})
    readonly property bool fresh: !!u.ready && !!u.available
    readonly property string words: !u.configured ? "Updates are not set up yet. Your parent sets them up once on this computer."
        : u.state === "installing" ? "Updating now. This takes a minute, and the screen will blink when it is done."
        : u.state === "downloading" ? "Getting the new version…"
        : u.state === "checking" ? "Looking for a new version…"
        : u.state === "building" ? "Getting the new version ready" + (u.progress >= 0 ? ", " + u.progress + "% done" : "") + ". You can keep using Feather."
        : u.state === "waiting" ? (u.waiting || "Waiting") + "."
        : u.state === "failed" || u.state === "rolled_back" ? u.error
        : u.waiting ? u.waiting
        : fresh ? "" : u.checked_at ? "Feather is up to date." : "Feather has not looked for a new version yet."

    function ask(op) { Theme.act(op, {}, function () {}) }

    Group {
        width: parent.width
        Cell { width: parent.width; icon: "feather"; tile: "#0a7f54"; title: "Feather OS"; value: "Version " + (page.u.current || "unknown"); last: !page.u.checked_at }
        Cell {
            width: parent.width; visible: !!page.u.checked_at; icon: "search"; tile: "#8e8e93"; title: "Last looked"; last: true
            value: page.u.checked_at ? Qt.formatDateTime(new Date(page.u.checked_at * 1000), "d MMM, hh:mm") : ""
        }
    }
    Rectangle {
        visible: page.fresh
        width: parent.width
        height: offer.height + 28
        radius: 14
        color: Theme.light ? Theme.s1 : Theme.s2
        border.color: Theme.line
        Column {
            id: offer
            x: 16; y: 14
            width: parent.width - 32
            spacing: 8
            Label {
                text: (page.u.parts || []).some(p => p.id === "feather") ? "Version " + page.u.available + " is here"
                    : "New: " + (page.u.parts || []).map(p => p.name).join(", ")
                width: parent.width; wrapMode: Text.WordWrap; size: 17; font.weight: Font.DemiBold
            }
            Muted { width: parent.width; visible: !!page.u.notes; text: page.u.notes || ""; textFormat: Text.PlainText; maximumLineCount: 8; elide: Text.ElideRight }
            Muted { width: parent.width; visible: !page.u.child_may; text: page.u.auto ? "It installs by itself." : page.u.asked ? "You asked. It waits for your parent." : "It waits for your parent." }
            Cta {
                visible: !page.u.child_may && !page.u.auto && !page.u.asked
                small: true
                enabled: !page.u.busy
                label: "Ask my parent"
                onClicked: page.ask("update_ask")
            }
            Cta {
                visible: !!page.u.child_may
                small: true
                enabled: !page.u.busy
                label: page.u.busy ? "Working…" : "Update now"
                onClicked: page.ask("update_now")
            }
        }
    }
    Muted { width: parent.width; visible: page.words !== ""; text: page.words; textFormat: Text.PlainText }
    Cta {
        visible: !!page.u.configured && !!page.u.child_may
        small: true; ghost: true
        enabled: !page.u.busy
        label: "Check now"
        onClicked: page.ask("update_check")
    }
}
