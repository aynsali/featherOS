// Opened from the date: notifications above, then the month.
import QtQuick
import "."

Rectangle {
    id: cal
    color: Theme.s1
    radius: 24
    readonly property var list: (S.messages || []).slice(0, 30)
    readonly property var date: new Date(M.now * 1000)
    property int shift: 0      // months forward or back from today
    readonly property var month: new Date(date.getFullYear(), date.getMonth() + shift, 1)
    readonly property var days: {
        var lead = (month.getDay() + 6) % 7, len = new Date(month.getFullYear(), month.getMonth() + 1, 0).getDate()
        var out = [], cells = Math.ceil((lead + len) / 7) * 7
        for (var i = 0; i < cells; i++) {
            var d = new Date(month.getFullYear(), month.getMonth(), i - lead + 1)
            out.push({n: d.getDate(), here: d.getMonth() === month.getMonth(), now: d.toDateString() === date.toDateString()})
        }
        return out
    }
    // The panel is as tall as what is in it: it shrinks when notifications are cleared and grows when one arrives
    // or a month needs six rows. Past this height the notifications scroll.
    readonly property int most: 560
    readonly property int listHeight: cal.list.length === 0 ? 24 : Math.ceil(rows.height)
    readonly property int want: Math.min(cal.most, 12 + 40 + cal.listHeight + 10 + month_.height + 12)
    readonly property int quick: S.calm ? 0 : 140
    property var leaving: ({})      // ids fading out; "all" for every one
    onWantChanged: sh.panelSize("calendar", cal.want)
    Component.onCompleted: { sh.panelSize("calendar", cal.want); sh.call("read_messages", {}, function () {}) }

    // the rows fade and close up first, then the messages are removed
    function clear(id) {
        var gone = {}
        gone[id || "all"] = true
        cal.leaving = gone
        after.what = id ? {id: id} : {}
        after.restart()
    }
    Timer { id: after; property var what; interval: cal.quick + 20; onTriggered: Theme.act("clear_messages", what, function () { cal.leaving = {} }, function () { cal.leaving = {} }) }

    Item {
        x: 12; y: 12
        width: parent.width - 24
        height: month_.y - 22
        Label { x: 8; y: 4; text: "Notifications"; size: 16; font.weight: Font.Medium }
        Cta { visible: cal.list.length > 0; small: true; ghost: true; label: "Clear all"; anchors.right: parent.right; onClicked: cal.clear("") }
        Flickable {
            id: scroll
            y: 40; width: parent.width; height: Math.max(0, parent.height - y)
            contentHeight: rows.height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Column {
                id: rows
                width: scroll.width
                Repeater {
                    model: cal.list
                    delegate: Item {
                        id: row
                        readonly property bool going: !!(cal.leaving.all || cal.leaving[modelData.id])
                        width: rows.width
                        height: going ? 0 : card.height + (index === cal.list.length - 1 ? 0 : 4)
                        opacity: going ? 0 : 1
                        clip: true
                        Behavior on height { NumberAnimation { duration: cal.quick; easing.type: Easing.OutCubic } }
                        Behavior on opacity { NumberAnimation { duration: cal.quick } }
                        Rectangle {
                            id: card
                            width: parent.width
                            height: words.height + 20
                            radius: 16
                            color: Theme.s2
                            Column {
                                id: words
                                x: 14; y: 10; width: parent.width - 58
                                spacing: 2
                                Label { width: parent.width; text: modelData.text; size: 13; wrapMode: Text.Wrap; maximumLineCount: 4; elide: Text.ElideRight }
                                Muted { text: (modelData.kind === "parent" ? "From your parent · " : "") + Theme.ago(modelData.at); size: 11 }
                            }
                            Tap {
                                anchors.right: parent.right; anchors.rightMargin: 8; anchors.verticalCenter: parent.verticalCenter
                                width: 30; height: 30
                                onClicked: cal.clear(modelData.id)
                                Rectangle { anchors.fill: parent; radius: 15; color: parent.hovered ? Theme.s3 : "transparent" }
                                Gl { anchors.centerIn: parent; size: 14; name: "close"; color: Theme.text2 }
                            }
                        }
                    }
                }
            }
        }
        Muted { visible: cal.list.length === 0; x: 8; y: 40; text: "No notifications" }
    }

    Rectangle {
        id: month_
        x: 12; anchors.bottom: parent.bottom; anchors.bottomMargin: 12
        width: parent.width - 24
        height: grid.height + 66
        radius: 18
        color: Theme.s2
        Label { id: monthName; x: 14; y: 12; text: Qt.locale("en_GB").standaloneMonthName(cal.month.getMonth()) + " " + cal.month.getFullYear(); size: 14; font.weight: Font.Medium }
        Tap {   // today's Hijri date, and the way to the Calendar
            readonly property var hijri: (S.salah || {}).hijri
            x: monthName.x + monthName.width + 6; y: 6; width: parent.width - x - 76; height: 30
            Accessible.name: "Open the Calendar"
            onClicked: sh.open("calendar")
            Muted { x: 4; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 4; elide: Text.ElideRight; size: 12; text: parent.hijri ? parent.hijri.day + " " + parent.hijri.name + " " + parent.hijri.year : "" }
        }
        Row {
            anchors.right: parent.right; anchors.rightMargin: 6; y: 4
            Repeater {
                model: [["chevl", -1], ["chevr", 1]]
                Tap {
                    width: 32; height: 32
                    onClicked: cal.shift += modelData[1]
                    Rectangle { anchors.fill: parent; radius: 16; color: parent.hovered ? Theme.s3 : "transparent" }
                    Gl { anchors.centerIn: parent; size: 16; name: modelData[0] }
                }
            }
        }
        Grid {
            id: grid
            x: 8; y: 42
            columns: 7
            readonly property real cell: (month_.width - 16) / 7
            Repeater {
                model: ["M", "T", "W", "T", "F", "S", "S"]
                Label { width: grid.cell; height: 20; horizontalAlignment: Text.AlignHCenter; text: modelData; size: 11; color: Theme.text3 }
            }
            Repeater {
                model: cal.days
                Item {
                    width: grid.cell; height: 30
                    Rectangle { visible: modelData.now; anchors.centerIn: parent; width: 28; height: 28; radius: 14; color: Theme.accent }
                    Label { anchors.centerIn: parent; text: modelData.n; size: 12; font.weight: modelData.now ? Font.Bold : Font.Normal; color: modelData.now ? Theme.accentText : modelData.here ? Theme.text : Theme.text3; opacity: modelData.here || modelData.now ? 1 : 0.5 }
                }
            }
        }
    }
}
