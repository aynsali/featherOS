// One number that matters, in the colour of what it counts.
import QtQuick
import "."

Rectangle {
    id: st
    property string meaning: "xp"
    property string value: ""
    property string label: ""
    property string icon: c.icon
    property real part: -1        // a bar under it, hidden when below zero
    readonly property var c: Reward.of(meaning)
    implicitHeight: Reward.size.tile
    height: implicitHeight
    radius: Reward.shape.card
    color: c.tint
    Rectangle {
        x: 14; y: 14; width: 36; height: 36; radius: 13; color: st.c.fill
        Gl { anchors.centerIn: parent; size: 20; name: st.icon; color: st.c.onFill }
    }
    Label { x: 60; y: 14 + (36 - height) / 2; width: parent.width - x - 12; text: st.value; size: Reward.text.statNumber; font.weight: Font.Bold; color: st.c.onTint; elide: Text.ElideRight; wrapMode: Text.NoWrap }
    Label { x: 14; y: 60; width: parent.width - 28; text: st.label; size: Reward.text.label; color: st.c.onTint; elide: Text.ElideRight; wrapMode: Text.NoWrap }
    RewardBar { visible: st.part >= 0; x: 14; y: parent.height - height - 14; width: parent.width - 28; meaning: st.meaning; value: st.part; thick: Reward.progress.barSmall; track: Theme.tint(st.c.onTint, 0.18) }
}
