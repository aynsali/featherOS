// What is meant to come later, kept in data/plan.json.
import QtQuick
import "."

Section {
    id: adv
    property bool open: false
    property var items: []
    onOpenChanged: if (open && !items.length) sh.call("sys.plan", {}, function (ok, data) { if (ok) adv.items = data })
    SettingRow {
        icon: "spark"; title: "Plan"; sub: "Ideas for later. They are not part of Feather yet."; link: true
        last: !adv.open
        onClicked: adv.open = !adv.open
    }
    Repeater {
        model: adv.open ? adv.items : []
        SettingRow {
            title: modelData.title || modelData.name || ""
            sub: modelData.note || modelData.text || modelData.sub || ""
            enabled: false
            last: index === adv.items.length - 1
        }
    }
}
