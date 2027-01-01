// One habit, routine or to-do: a round tick, its picture, its name, and its steps under it.
import QtQuick
import FeatherUI 1.0

Rectangle {
    id: row
    property var it: ({})
    property bool edit: true
    signal tick(bool on, int step)
    signal change()
    readonly property bool done: !!it.done
    readonly property var steps: it.steps || []
    height: 56 + (steps.length && !done ? steps.length * 34 + 6 : 0)
    radius: 18
    color: Theme.s3
    Tap {
        id: box
        x: 12; y: 10; width: 36; height: 36; ringRadius: 18
        Accessible.name: (row.done ? "Done: " : "Not done: ") + (row.it.title || "")
        onClicked: row.tick(!row.done, -1)
        Rectangle {
            anchors.fill: parent; anchors.margins: 3; radius: 15
            color: row.done ? Reward.done.fill : "transparent"
            border.width: row.done ? 0 : 2; border.color: Theme.text3
            Gl { visible: row.done; anchors.centerIn: parent; size: 18; name: "check"; color: Reward.done.onFill }
        }
    }
    readonly property bool pictured: it.kind !== "task"   // habits and routines have a picture of their own
    readonly property int indent: pictured ? 100 : 60
    Image { visible: row.pictured; x: 56; y: 11; width: 34; height: 34; sourceSize: Qt.size(34, 34); source: row.pictured ? Theme.img("pic", "habit-" + (row.it.icon || "star")) : "" }
    Column {
        x: row.indent; y: 28 - height / 2; width: row.width - x - (row.edit ? 56 : 14)
        Label { width: parent.width; elide: Text.ElideRight; text: row.it.title || ""; size: 15; font.weight: Font.DemiBold; color: row.done ? Theme.text2 : Theme.text; font.strikeout: row.done && row.it.kind === "task" }
        Label {
            visible: text !== ""
            width: parent.width; elide: Text.ElideRight; size: 12
            color: row.it.late ? Reward.quest.bar : Theme.text2
            text: [row.it.waiting ? "Waiting for your parent" : row.it.back ? "Your parent sent this back" : "", row.it.late ? "Was due " + new Date(row.it.due + "T12:00:00").toLocaleDateString(Qt.locale("en_GB"), "ddd d MMM") : "", row.it.priority === 2 ? "Important" : "",
                   row.it.streak > 1 ? row.it.streak + " days in a row" : "", row.it.by === "parent" ? "From your parent" : ""].filter(function (x) { return x }).join("  ·  ")
        }
    }
    IconBtn { visible: row.edit && row.it.by !== "parent"; anchors.right: parent.right; anchors.rightMargin: 10; y: 10; icon: "pencil"; name: "Change " + (row.it.title || ""); onClicked: row.change() }
    Column {
        visible: row.steps.length > 0 && !row.done
        x: row.indent; y: 54; width: row.width - x - 14
        Repeater {
            model: row.steps
            Tap {
                required property int index
                required property string modelData
                readonly property bool on: !!(row.it.ticks || [])[index]
                width: parent.width; height: 34; ringRadius: 10
                Accessible.name: modelData
                onClicked: row.tick(!on, index)
                Rectangle { y: 8; width: 18; height: 18; radius: 9; color: parent.on ? Reward.done.fill : "transparent"; border.width: parent.on ? 0 : 2; border.color: Theme.text3
                    Gl { visible: parent.parent.on; anchors.centerIn: parent; size: 11; name: "check"; color: Reward.done.onFill } }
                Label { x: 28; y: 8; width: parent.width - x; elide: Text.ElideRight; text: parent.modelData; size: 13; color: parent.on ? Theme.text2 : Theme.text }
            }
        }
    }
}
