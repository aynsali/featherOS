import QtQuick
import QtQuick.Layouts
import "."

Row {
    property var cost: ({})
    property int coinSize: 17
    spacing: 6
    Repeater {
        model: ["g", "s", "b"].filter(function (k) { return cost && cost[k] !== undefined })
        Row {
            spacing: 4
            Coin { kind: modelData; size: coinSize; anchors.verticalCenter: parent.verticalCenter }
            Label { text: cost[modelData]; size: 13; font.weight: Font.Bold; anchors.verticalCenter: parent.verticalCenter }
        }
    }
}
