import QtQuick
import QtQuick.Layouts
import "."

ColumnLayout {
    id: q
    spacing: 14
    property var ayat: []
    Component.onCompleted: {
        Theme.act("sys.ayat", {}, function (a) { q.ayat = a })
        Theme.act("reading_start")
    }
    RowLayout {
        Label { Layout.fillWidth: true; text: "Al-Mulk, verses 1 to 4"; size: 22; tight: -0.025; font.weight: Font.DemiBold }
        Cta { label: S.read ? "Read today" : S.reading_waiting ? "Waiting for your parent" : "I finished reading"; enabled: !S.read && !S.reading_waiting; onClicked: Theme.act("reading_done", {}, function () { sh.note("Sent to your parent. XP comes when they approve.") }) }
    }
    Scroll {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Repeater {
            model: q.ayat
            Rectangle {
                width: parent.width
                height: verse.height + 24
                radius: 22
                color: Theme.s1
                Text {
                    id: verse
                    x: 22; y: 12
                    width: parent.width - 44
                    text: modelData
                    textFormat: Text.PlainText
                    color: Theme.text
                    font.family: "Amiri Quran"
                    font.pixelSize: 30
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    lineHeight: 1.05
                }
            }
        }
    }
}
