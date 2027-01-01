// Opening a chest: it rattles, the lid bursts open with light, and what was in it flies out one by one.
import QtQuick
import "."

Item {
    id: scene
    property string tier: "gold"
    property string title: "Gold chest"
    property string why: "You moved up a league"
    property var rewards: [{icon: "coin", meaning: "coin", text: "gold coins", n: 5}, {icon: "star", meaning: "xp", text: "XP", n: 120}, {icon: "gift", meaning: "token", text: "15 minute game pass", n: 1}]
    property int shown: 0              // how many rewards have flown out
    property bool finished: false
    signal collected()
    clip: true
    function open() { run.stop(); deal.stop(); done.stop(); shown = 0; finished = false; light.opacity = 0; light.scale = 0.3; chest.lift = 0; run.restart() }

    Rectangle { anchors.fill: parent; color: Reward.surface.bg; opacity: 0.97 }
    Image {
        id: light
        width: 620; height: 620; sourceSize: Qt.size(620, 620)
        x: parent.width / 2 - width / 2; y: chest.y + chest.height * 0.46 - height / 2
        source: Theme.img("rays", scene.tier === "gem" ? "ff9be0" : scene.tier === "silver" ? "bfe0ff" : "ffd257")
        opacity: 0; scale: 0.3
        RotationAnimation on rotation { running: light.opacity > 0 && !Reward.calm; from: 0; to: 360; duration: 14000; loops: Animation.Infinite }
    }
    Rectangle {   // the rays fade out behind the words
        width: parent.width; height: 196
        gradient: Gradient {
            GradientStop { position: 0; color: Reward.surface.bg }
            GradientStop { position: 0.55; color: Reward.surface.bg }
            GradientStop { position: 1; color: Theme.tint(Reward.surface.bg, 0) }
        }
    }
    Label { y: 30; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: scene.title; size: 28; font.weight: Font.Bold; color: Reward.surface.text }
    Label { y: 68; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: scene.why; size: 15; color: Reward.surface.text2 }
    ChestArt { id: chest; tier: scene.tier; width: 300; x: parent.width / 2 - width / 2; y: 110 }
    Rectangle { id: flash; x: parent.width / 2 - width / 2; y: chest.y + 150 - height / 2; width: 60; height: 60; radius: width / 2; color: "#ffffff"; opacity: 0 }

    readonly property int cardWidth: Math.min(190, Math.floor((width - 40) / Math.max(1, rewards.length)) - 16)
    Row {
        id: list
        anchors.horizontalCenter: parent.horizontalCenter; y: 440; spacing: 16
        Repeater {
            model: scene.rewards
            Rectangle {
                id: won
                required property var modelData
                required property int index
                readonly property var c: Reward.of(modelData.meaning)
                readonly property bool out: scene.shown > index
                property bool landed: false
                property int count: 0
                onOutChanged: { landed = false; count = 0; if (out) Reward.calm ? landed = true : arrive.restart() }
                Timer { id: arrive; interval: 430; onTriggered: won.landed = true }
                NumberAnimation on count { running: won.landed; from: 0; to: won.modelData.n; duration: 520; easing.type: Easing.OutCubic }
                width: scene.cardWidth; height: 112; radius: 24
                clip: false
                color: c.tint; border.width: 2; border.color: c.line
                opacity: landed ? 1 : 0; scale: landed ? 1 : 0.7
                Behavior on opacity { enabled: !Reward.calm; NumberAnimation { duration: 160 } }
                Behavior on scale { enabled: !Reward.calm; NumberAnimation { duration: 280; easing.type: Easing.OutBack } }
                Coin { visible: won.modelData.meaning === "coin"; anchors.horizontalCenter: parent.horizontalCenter; y: 10; kind: won.modelData.kind || "g"; size: 42 }
                Rectangle { visible: won.modelData.meaning !== "coin"; anchors.horizontalCenter: parent.horizontalCenter; y: 10; width: 42; height: 42; radius: 21; color: won.c.fill
                    Gl { anchors.centerIn: parent; size: 24; name: won.modelData.icon; color: won.c.onFill } }
                Label { y: 56; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: "+" + won.count; size: 24; font.weight: Font.Bold; color: won.c.onTint }
                Label { y: 87; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: won.modelData.text; size: 11; color: won.c.onTint }
            }
        }
    }
    Repeater {
        model: scene.rewards
        Item {
            id: burst
            required property var modelData
            required property int index
            readonly property var c: Reward.of(modelData.meaning)
            readonly property bool out: scene.shown > index
            Repeater {
                model: Reward.calm ? 0 : 7
                Item {
                    id: bit
                    required property int index
                    property real t: 0
                    readonly property real side: (index - 3) * 26
                    readonly property real x0: scene.width / 2 + side * 0.4
                    readonly property real y0: chest.y + chest.height * 0.45
                    readonly property real x1: list.x + burst.index * (scene.cardWidth + list.spacing) + scene.cardWidth / 2 + side * 0.35
                    readonly property real y1: list.y + 32
                    readonly property real xm: (x0 + x1) / 2 + side * 2.2
                    readonly property real ym: chest.y - 40 - (index % 3) * 34
                    visible: t > 0 && t < 1
                    x: (1 - t) * (1 - t) * x0 + 2 * (1 - t) * t * xm + t * t * x1
                    y: (1 - t) * (1 - t) * y0 + 2 * (1 - t) * t * ym + t * t * y1
                    SequentialAnimation {
                        id: fly
                        PauseAnimation { duration: bit.index * 45 }
                        NumberAnimation { target: bit; property: "t"; from: 0.001; to: 1; duration: 520; easing.type: Easing.InOutSine }
                    }
                    Connections { target: burst; function onOutChanged() { if (burst.out && !Reward.calm) fly.restart(); else bit.t = 0 } }
                    Coin { visible: burst.modelData.meaning === "coin"; anchors.centerIn: parent; kind: burst.modelData.kind || "g"; size: 26 }
                    Rectangle {   // a gem for a pass
                        visible: burst.modelData.meaning === "token"; anchors.centerIn: parent; width: 17; height: 17; rotation: 45 + bit.t * 180; radius: 3
                        color: burst.c.fill; border.width: 2; border.color: "#ffffff"
                    }
                    Gl { visible: burst.modelData.meaning !== "coin" && burst.modelData.meaning !== "token"; anchors.centerIn: parent; size: 24; name: "star"; color: burst.c.bar; rotation: bit.t * 220 }
                }
            }
        }
    }
    GameButton { anchors.horizontalCenter: parent.horizontalCenter; y: 574; meaning: "coin"; label: "Collect"; visible: scene.finished; onClicked: scene.collected() }

    SequentialAnimation {
        id: run
        PauseAnimation { duration: 350 }
        ScriptAction { script: chest.shaking = true }
        PauseAnimation { duration: 1150 }
        ScriptAction { script: chest.shaking = false }
        ParallelAnimation {
            NumberAnimation { target: chest; property: "lift"; from: 0; to: 1; duration: 340; easing.type: Easing.OutBack }
            NumberAnimation { target: light; property: "opacity"; to: 0.75; duration: 260 }
            NumberAnimation { target: light; property: "scale"; to: 1; duration: 520; easing.type: Easing.OutCubic }
            SequentialAnimation {
                NumberAnimation { target: flash; property: "opacity"; from: 0; to: 0.9; duration: 90 }
                ParallelAnimation {
                    NumberAnimation { target: flash; property: "width"; from: 60; to: 420; duration: 320 }
                    NumberAnimation { target: flash; property: "height"; from: 60; to: 420; duration: 320 }
                    NumberAnimation { target: flash; property: "opacity"; to: 0; duration: 320 }
                }
            }
        }
        PauseAnimation { duration: 150 }
        ScriptAction { script: deal.restart() }
    }
    Timer {
        id: deal
        interval: Reward.calm ? 60 : 520; repeat: true; triggeredOnStart: true
        onTriggered: {
            if (scene.shown < scene.rewards.length) scene.shown += 1
            else { stop(); done.restart() }
        }
    }
    Timer { id: done; interval: Reward.calm ? 0 : 500; onTriggered: scene.finished = true }
}
