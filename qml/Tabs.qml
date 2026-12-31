import QtQuick
import "."

Item {
    id: tabs
    property var list: []   // [[key, label]]
    property string current
    property bool hover: false
    signal picked(string key)
    implicitWidth: row.width
    implicitHeight: 30
    readonly property int at: { for (var i = 0; i < list.length; i++) if (list[i][0] === current) return i; return 0 }
    property Item pill: null
    function seat() { pill = rep.itemAt(at) }
    onAtChanged: seat()
    Rectangle {
        visible: tabs.pill !== null
        x: tabs.pill ? tabs.pill.x : 0
        width: tabs.pill ? tabs.pill.width : 0
        height: 30
        radius: 15
        color: Theme.tonal
        Behavior on x { NumberAnimation { duration: 450; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
        Behavior on width { NumberAnimation { duration: 450; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
    }
    Row {
        id: row
        spacing: 4
        Repeater {
            id: rep
            model: tabs.list
            onItemAdded: tabs.seat()
            Tap {
                readonly property string icon: modelData.length > 2 ? modelData[2] : ""
                implicitWidth: t.implicitWidth + 28 + (icon ? 22 : 0)
                implicitHeight: 30
                onClicked: tabs.picked(modelData[0])
                onEntered: if (tabs.hover) tabs.picked(modelData[0])
                Gl { visible: !!parent.icon; x: 13; anchors.verticalCenter: parent.verticalCenter; size: 15; name: parent.icon || "spark"; color: t.color }
                Label { id: t; anchors.centerIn: parent; anchors.horizontalCenterOffset: parent.icon ? 11 : 0; text: modelData[1]; size: 13; color: tabs.current === modelData[0] ? Theme.tonalText : Theme.text2; Behavior on color { ColorAnimation { duration: 200 } } }
            }
        }
    }
}
