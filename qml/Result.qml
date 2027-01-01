import QtQuick
import "."

Item {
    id: r
    property var result: ({title: "", stars: 0, text: "", retry: ""})
    signal back()
    signal again()
    onVisibleChanged: if (visible) play()
    function play() { spin.restart(); a.go(); b.go(); c.go(); d.go() }
    Column {
        anchors.centerIn: parent
        spacing: 14
        width: parent.width
        Emblem {
            id: em
            size: 84
            anchors.horizontalCenter: parent.horizontalCenter
            transform: Rotation { id: turn; origin.x: 42; origin.y: 42; axis { x: 0; y: 1; z: 0 } }
            ParallelAnimation {
                id: spin
                NumberAnimation { target: turn; property: "angle"; from: -720; to: 0; duration: 1300; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.ease }
                NumberAnimation { target: em; property: "scale"; from: 0.3; to: 1; duration: 1300; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.ease }
                NumberAnimation { target: em; property: "opacity"; from: 0; to: 1; duration: 400 }
            }
        }
        Item {
            id: title
            width: parent.width
            height: heading.height
            Label { id: heading; anchors.horizontalCenter: parent.horizontalCenter; text: r.result.title; size: 38; tight: -0.035; font.weight: Font.DemiBold }
        }
        Item {
            id: stars
            visible: r.result.stars > 0
            width: parent.width
            height: 44
            Pips { anchors.horizontalCenter: parent.horizontalCenter; count: r.result.stars; size: 44 }
        }
        Item {
            id: words
            width: parent.width
            height: said.height
            Muted { id: said; width: parent.width; horizontalAlignment: Text.AlignHCenter; text: r.result.text }
        }
        Item {
            id: buttons
            width: parent.width
            height: 44
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 12
                Cta { visible: !!r.result.retry; ghost: true; label: "Try again"; onClicked: r.again() }
                GameButton { id: take; visible: S.ready.length > 0; meaning: "coin"; icon: "coin"; label: "Claim coins"; implicitHeight: 48; onClicked: burst.claim(take, null) }
                Cta { ghost: true; label: "Done"; onClicked: r.back() }
            }
        }
    }
    Enter { id: a; item: title; delay: 450; rise: 22; from: 1 }
    Enter { id: b; item: stars; delay: 570; rise: 22; from: 0.8 }
    Enter { id: c; item: words; delay: 690; rise: 22; from: 1 }
    Enter { id: d; item: buttons; delay: 810; rise: 22; from: 1 }
    CoinBurst { id: burst }
}
