// Adding or changing a habit, a routine or a to-do. Everything is picked by pressing; only the name and the
// steps are typed.
import QtQuick
import FeatherUI 1.0

Rectangle {
    id: sheet
    property string itemId: ""
    property string kind: "task"
    property string block: "any"
    property string art: "star"
    property var days: [true, true, true, true, true, true, true]
    property string due: ""
    property string repeat: ""
    property int priority: 0
    property var steps: []
    property string today: S.day || ""
    property string problem: ""
    signal done()
    color: Theme.tint(Theme.frame, 0.86)
    MouseArea { anchors.fill: parent; onClicked: {} }

    function plus(date, n) { var d = new Date(date + "T12:00:00"); d.setDate(d.getDate() + n); return Qt.formatDate(d, "yyyy-MM-dd") }
    function begin(it, date) {
        itemId = it ? it.id : ""
        kind = it ? it.kind : "task"
        block = it ? it.block : "any"
        art = it ? it.icon : "star"
        days = it && it.days ? it.days.slice() : [true, true, true, true, true, true, true]
        due = it ? (it.due || "") : (date || "")
        repeat = it ? (it.repeat || "") : ""
        priority = it ? (it.priority || 0) : 0
        steps = it && it.steps ? it.steps.slice() : []
        name.text = it ? it.title : ""
        step.text = ""
        problem = ""
        visible = true
        name.take()
    }
    function save() {
        var list = steps.slice()
        if (step.text.trim()) list.push(step.text.trim())
        var a = {kind: kind, title: name.text, block: block, icon: art, days: days, due: due, repeat: repeat, priority: priority, steps: list}
        if (itemId) a.id = itemId
        Theme.act("day_save", a, function () { sheet.visible = false; sheet.done() }, function (why) { sheet.problem = why })
    }

    component Choice: Row {
        id: choice
        property var model: []          // [value, words]
        property var value
        signal picked(var v)
        spacing: 6
        Repeater {
            model: choice.model
            Cta { required property var modelData; small: true; ghost: choice.value !== modelData[0]; label: modelData[1]; onClicked: choice.picked(modelData[0]) }
        }
    }
    component Heading: Label { size: 12; font.weight: Font.Medium; color: Theme.text2 }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(560, parent.width - 40)
        height: Math.min(form.height + 40, parent.height - 24)
        radius: 28
        color: Theme.s2
        Scroll {
            anchors.fill: parent; anchors.margins: 20
            Column {
                id: form
                width: parent.width
                spacing: 10
                Label { text: sheet.itemId ? "Change it" : "Add to my day"; size: 20; font.weight: Font.Bold }
                Choice { visible: !sheet.itemId; model: [["task", "To-do"], ["habit", "Habit"], ["routine", "Routine"]]; value: sheet.kind; onPicked: function (v) { sheet.kind = v } }
                Field { id: name; width: parent.width; hint: sheet.kind === "habit" ? "Read a book" : sheet.kind === "routine" ? "Morning" : "Pack the school bag"; onAccepted: sheet.save() }
                Heading { text: "When in the day" }
                Flow {
                    width: parent.width; spacing: 6
                    Repeater {
                        model: [["any", "Any time"], ["fajr", "After Fajr"], ["dhuhr", "After Dhuhr"], ["asr", "After Asr"], ["maghrib", "After Maghrib"], ["isha", "After Isha"]]
                        Cta { required property var modelData; small: true; ghost: sheet.block !== modelData[0]; label: modelData[1]; onClicked: sheet.block = modelData[0] }
                    }
                }
                Heading { visible: sheet.kind !== "task"; text: "Picture" }
                Flow {
                    visible: sheet.kind !== "task"; width: parent.width; spacing: 4
                    Repeater {
                        model: ["book", "water", "bed", "run", "tooth", "tidy", "plant", "pencil", "heart", "star"]
                        Tap {
                            required property string modelData
                            width: 46; height: 46; ringRadius: 14; Accessible.name: modelData
                            onClicked: sheet.art = modelData
                            Rectangle { anchors.fill: parent; radius: 14; color: sheet.art === parent.modelData ? Theme.sel : "transparent" }
                            Image { anchors.centerIn: parent; width: 34; height: 34; sourceSize: Qt.size(34, 34); source: Theme.img("pic", "habit-" + parent.modelData) }
                        }
                    }
                }
                Heading { visible: sheet.kind !== "task"; text: "Which days" }
                Row {
                    visible: sheet.kind !== "task"; spacing: 6
                    Repeater {
                        model: ["Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"]
                        Cta {
                            required property int index
                            required property string modelData
                            small: true; ghost: !sheet.days[index]; label: modelData
                            onClicked: { var d = sheet.days.slice(); d[index] = !d[index]; sheet.days = d }
                        }
                    }
                }
                Heading { visible: sheet.kind === "routine"; text: "Steps" }
                Column {
                    visible: sheet.kind === "routine"; width: parent.width; spacing: 6
                    Repeater {
                        model: sheet.steps
                        Row {
                            required property int index
                            required property string modelData
                            spacing: 8
                            Label { anchors.verticalCenter: parent.verticalCenter; width: form.width - 52; elide: Text.ElideRight; text: (parent.index + 1) + ".  " + parent.modelData; size: 14 }
                            IconBtn { size: 30; icon: "close"; name: "Remove this step"; onClicked: { var s = sheet.steps.slice(); s.splice(parent.index, 1); sheet.steps = s } }
                        }
                    }
                    Field { id: step; width: parent.width; hint: "Type a step, then press Enter"; onAccepted: if (text.trim()) { sheet.steps = sheet.steps.concat([text.trim()]); text = "" } }
                }
                Heading { visible: sheet.kind === "task"; text: "For which day" }
                Row {
                    visible: sheet.kind === "task"; spacing: 6
                    Choice { model: [["", "Today"], [sheet.plus(sheet.today || "2027-01-01", 1), "Tomorrow"]]; value: sheet.due === sheet.today ? "" : sheet.due; onPicked: function (v) { sheet.due = v } }
                    IconBtn { size: 34; icon: "chevl"; name: "A day earlier"; onClicked: sheet.due = sheet.plus(sheet.due || sheet.today, -1) }
                    Label { anchors.verticalCenter: parent.verticalCenter; size: 13; text: new Date((sheet.due || sheet.today) + "T12:00:00").toLocaleDateString(Qt.locale("en_GB"), "ddd d MMM") }
                    IconBtn { size: 34; icon: "chevr"; name: "A day later"; onClicked: sheet.due = sheet.plus(sheet.due || sheet.today, 1) }
                }
                Heading { visible: sheet.kind === "task"; text: "Again" }
                Choice { visible: sheet.kind === "task"; model: [["", "Once"], ["daily", "Every day"], ["weekly", "Every week"]]; value: sheet.repeat; onPicked: function (v) { sheet.repeat = v } }
                Choice { visible: sheet.kind === "task"; model: [[0, "Normal"], [2, "Important"]]; value: sheet.priority; onPicked: function (v) { sheet.priority = v } }
                Label { visible: sheet.problem !== ""; width: parent.width; wrapMode: Text.Wrap; text: sheet.problem; size: 13; color: Reward.quest.bar }
                Row {
                    spacing: 8
                    Cta { label: "Save"; onClicked: sheet.save() }
                    Cta { ghost: true; label: "Cancel"; onClicked: sheet.visible = false }
                    Cta { visible: sheet.itemId !== ""; ghost: true; icon: "trash"; label: "Delete"; onClicked: Theme.act("day_delete", {id: sheet.itemId}, function () { sheet.visible = false }, function (why) { sheet.problem = why }) }
                }
            }
        }
    }
}
