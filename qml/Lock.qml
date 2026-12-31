import QtQuick
import "."

Rectangle {
    id: lock
    color: "#05080a"
    property bool asking: false
    property string err: ""
    property int minutes: 30
    readonly property string why: S.lock || "break"
    readonly property var words: ({parent: ["Locked by your parent", S.lock_note || "Ask them to unlock it."], bedtime: ["Time to sleep", "The computer opens again at " + S.settings.bed_off + "."],
                                   time: ["Screen time is used up", "Great work today. It opens again tomorrow."], break: ["On a break", "Your screen time is paused."]})[why] || ["Locked", ""]
    function reset() { asking = false; err = ""; minutes = 30; pw.text = "" }
    onWhyChanged: reset()
    Connections {
        target: sh
        function onLockShown() { lock.reset(); arrive.go() }
    }
    Enter { id: arrive; item: face; time: 800 }
    SequentialAnimation {
        id: shake
        NumberAnimation { target: nudge; property: "x"; to: -12; duration: 90 }
        NumberAnimation { target: nudge; property: "x"; to: 11; duration: 110 }
        NumberAnimation { target: nudge; property: "x"; to: -6; duration: 110 }
        NumberAnimation { target: nudge; property: "x"; to: 0; duration: 140 }
    }
    function go() {
        sh.call("parent_here", {password: pw.text, minutes: lock.minutes}, function (ok, data) {
            if (ok) lock.reset()
            else { lock.err = data; pw.text = ""; shake.restart() }
        })
    }
    Image {
        anchors.fill: parent
        opacity: 0.3
        source: width > 0 ? Theme.img("wall", S.wall, "0") : ""
        sourceSize: Qt.size(width, height)
    }
    Item {
        id: face
        anchors.fill: parent
    Column {
        anchors.centerIn: parent
        spacing: 14
        Emblem { size: 72; anchors.horizontalCenter: parent.horizontalCenter }
        Label { anchors.horizontalCenter: parent.horizontalCenter; text: Theme.time(M.now); size: 88; tight: -0.05; font.weight: Font.DemiBold; color: "#f4f7f5" }
        Label { anchors.horizontalCenter: parent.horizontalCenter; text: lock.words[0]; size: 22; tight: -0.025; font.weight: Font.DemiBold; color: "#f4f7f5" }
        Muted { anchors.horizontalCenter: parent.horizontalCenter; width: Math.min(520, implicitWidth); horizontalAlignment: Text.AlignHCenter; text: lock.words[1]; color: "#c3ccc8" }
        Cta { visible: lock.why === "break"; anchors.horizontalCenter: parent.horizontalCenter; label: "I am back"; onClicked: sh.breakEnd() }
        Row {
            visible: lock.why !== "break" && !lock.asking
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 12
            Cta { ghost: true; label: "Parent is here"; onClicked: { lock.asking = true; pw.take() } }
            Cta { ghost: true; label: "Shut down"; onClicked: Theme.act("power", {action: "off"}) }
        }
        Row {
            visible: lock.why !== "break" && lock.asking
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 12
            transform: Translate { id: nudge }
            Field { id: pw; secret: true; hint: "Parent password"; onAccepted: lock.go() }
            Rectangle {
                width: seg.width + 8; height: 44; radius: 22; color: Theme.s2
                Row {
                    id: seg
                    x: 4; anchors.verticalCenter: parent.verticalCenter
                    Repeater {
                        model: [15, 30, 60]
                        Tap {
                            width: t.implicitWidth + 24; height: 36
                            onClicked: { lock.minutes = modelData; pw.take() }
                            Rectangle { anchors.fill: parent; radius: 18; color: lock.minutes === modelData ? Theme.accent : "transparent" }
                            Label { id: t; anchors.centerIn: parent; text: modelData < 60 ? modelData + " min" : "1 hour"; size: 13; color: lock.minutes === modelData ? Theme.accentText : Theme.text }
                        }
                    }
                }
            }
            Cta { label: "Unlock"; onClicked: lock.go() }
        }
        Label { visible: lock.asking; anchors.horizontalCenter: parent.horizontalCenter; text: lock.err; color: Theme.lesson; font.weight: Font.DemiBold; height: 20 }
        Cta { visible: lock.why !== "break" && lock.asking; anchors.horizontalCenter: parent.horizontalCenter; small: true; ghost: true; label: "Cancel"; onClicked: lock.reset() }
    }
    }

    // the volume and brightness keys work here too; the drawer cannot reach above the lock, so the level shows here
    Rectangle {
        id: meter
        property string kind: "sound"
        property var level
        x: (parent.width - width) / 2
        y: parent.height - 110
        width: 280; height: 48; radius: 24
        color: Theme.frame
        border.color: Theme.line
        opacity: 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: 200 } }
        Gl { x: 18; anchors.verticalCenter: parent.verticalCenter; size: 18; name: meter.kind === "sound" ? "vol" : "sun"; color: Theme.text2 }
        Rectangle {
            x: 48; anchors.verticalCenter: parent.verticalCenter
            width: 212; height: 8; radius: 4
            color: Theme.s2
            Rectangle { height: 8; radius: 4; color: Theme.accent; width: typeof meter.level === "number" ? 212 * meter.level / 100 : 0; Behavior on width { NumberAnimation { duration: 140 } } }
        }
        Timer { id: fade; interval: 1600; onTriggered: meter.opacity = 0 }
        Connections {
            target: sh
            ignoreUnknownSignals: true
            function onKeyLevel(kind, level) { meter.kind = kind; meter.level = level; meter.opacity = 1; fade.restart() }
        }
    }
}
