import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes
import "."

Rectangle {
    id: desk
    color: Theme.frame
    property string pick    // the path the child chose on the home card
    readonly property var paths: Theme.tracks()
    readonly property bool own: paths.some(function (p) { return p.kind !== "" })
    readonly property var next: Theme.nextLesson(pick)
    readonly property string track: pick || (next ? next.track : paths.length ? paths[0].track : "Python")
    readonly property int remaining: S.limit - S.used

    Item {
        id: screen
        x: M.fs ? 0 : 12
        y: x
        width: desk.width - x - 60
        height: desk.height - 2 * y

        // the old picture stays until the new one is ready, then they cross-fade
        Image {
            id: under
            anchors.fill: parent
        }
        Image {
            id: over
            anchors.fill: parent
            source: width > 0 ? Theme.img("wall", S.wall, "30") + (Theme.light ? "/daylight" : "/shade") : ""
            sourceSize: Qt.size(width, height)
            onSourceChanged: { opacity = 0; fade.restart() }
            NumberAnimation { id: fade; target: over; property: "opacity"; from: 0; to: 1; duration: 450; onFinished: under.source = over.source }
        }

        // ---------- home ----------
        Flickable {
            id: home
            readonly property bool here: M.ws === 0
            opacity: here ? 1 : 0
            scale: here ? 1 : 0.96
            visible: opacity > 0.01
            Behavior on opacity { NumberAnimation { duration: 260; easing.type: Easing.OutCubic } }
            Behavior on scale { NumberAnimation { duration: 500; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
            anchors.fill: parent
            clip: true
            contentWidth: width
            contentHeight: sheet.height + sheet.y + (M.fs ? 24 : 92)    // the dock floats over the bottom of the screen
            boundsBehavior: Flickable.StopAtBounds
            NumberAnimation { id: glide; target: home; property: "contentY"; duration: 550; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.ease }
            function to(y) { glide.stop(); glide.to = Math.max(0, Math.min(y, contentHeight - height)); glide.start() }

        Column {
            id: sheet
            x: 18; y: M.fs ? 46 : 36    // clear of the island
            width: home.width - 36
            spacing: 14

            RowLayout {
                id: hello
                x: 6
                width: parent.width - 12
                spacing: 12
                Column {
                    Layout.fillWidth: true
                    Label {
                        text: { var h = new Date(M.now * 1000).getHours(); return "Good " + (h < 12 ? "morning" : h < 17 ? "afternoon" : "evening") }
                        size: 38; tight: -0.035; font.weight: Font.DemiBold; style: Text.Raised; styleColor: "#66000000"; color: "#ffffff"
                    }
                    Label { text: Theme.date(M.now, "dddd d MMMM") + ". " + (S.ready.length ? "You have rewards to claim." : desk.next ? "Your next lesson is ready." : "You finished every lesson."); style: Text.Raised; styleColor: "#88000000"; color: "#f2ffffff" }
                }
                Stat { title: "" + S.streak; sub: "day streak"; Gl { size: 22; name: "feather"; color: Theme.streak } }
                Stat { app: "rewards"; Price { cost: S.wallet; coinSize: 22; spacing: 12 } }
                Stat {
                    app: "rewards"; title: "Level " + S.level
                    sub: S.ready.length ? S.ready.length + " reward" + (S.ready.length === 1 ? "" : "s") + " ready" : Math.max(0, S.xp_to - S.xp) + " XP to go"
                    Item { width: 30; height: 30; Ring { width: 30; height: 30; radius_: 12; thick: 4; value: (S.xp - S.xp_from) / Math.max(1, S.xp_to - S.xp_from) } }
                }
            }

            // the first view ends above the dock: the path and the rings, then the second row
            Item {
                id: cards
                width: parent.width
                // on a short screen the second row does not fit, so it starts below the fold with the rest
                readonly property int room: home.height - sheet.y - hello.height - sheet.spacing - (M.fs ? 30 : 92)
                readonly property bool tight: room - second.height - sheet.spacing < 300
                height: Math.max(290, tight ? room : room - second.height - sheet.spacing)
                readonly property real side: Math.max(250, Math.min(340, Math.round(width * 0.27)))
                HomeJourney {
                    id: journey
                    width: cards.width - cards.side - 14
                    height: cards.height
                    next: desk.next
                    track: desk.track
                    paths: desk.paths
                    chooser: desk.own
                    onPicked: function (name) { desk.pick = name }
                }
                HomeRings {
                    id: today
                    x: cards.width - width
                    width: cards.side
                    height: cards.height
                }
            }
            // the rest starts past the bottom of the screen, so nothing peeks out from behind the dock
            Item { visible: cards.tight; width: 1; height: M.fs ? 16 : 70 }
            HomeRow { id: second; width: parent.width; height: 148 }
            Item { visible: !cards.tight; width: 1; height: M.fs ? 16 : 70 }
            HomeQuests { id: quests; width: parent.width }
            HomeMore { id: rest; width: parent.width }
        }
        }
        Rectangle {
            visible: home.visible && home.contentHeight > home.height
            x: parent.width - 9
            y: 40 + home.visibleArea.yPosition * (parent.height - 80)
            width: 5; radius: 2.5
            height: home.visibleArea.heightRatio * (parent.height - 80)
            color: Theme.tint(Theme.text, home.moving || glide.running ? 0.6 : 0.3)
        }

        Tap {
            id: down
            visible: M.ws === 0
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height - (M.fs ? 26 : 87)
            width: 44; height: 18; ringRadius: 9
            readonly property bool below: home.contentY > 40
            onClicked: home.to(below ? 0 : sheet.y + (cards.tight ? second.y - 50 : second.y + second.height - 2))
            Rectangle { anchors.fill: parent; radius: 9; color: Theme.tint(Theme.frame, 0.78) }
            Gl { anchors.centerIn: parent; size: 13; name: "down"; rotation: down.below ? 180 : 0 }
        }

        // ---------- the other workspaces ----------
        Column {
            id: shelf
            visible: M.ws !== 0
            anchors.centerIn: parent
            anchors.verticalCenterOffset: M.fs ? 0 : -28
            spacing: 28
            Label { anchors.horizontalCenter: parent.horizontalCenter; text: Theme.spaces[M.ws][1]; size: 38; tight: -0.035; font.weight: Font.DemiBold; style: Text.Raised; styleColor: "#66000000"; color: "#ffffff" }
            Flow {
                id: tiles
                readonly property int count: Theme.shelves[M.ws].length
                width: Math.min(screen.width - 40, count * 184 + Math.max(0, count - 1) * 16)
                spacing: 16
                Repeater {
                    model: Theme.shelves[M.ws]
                    Tap {
                        width: 184
                        height: 206
                        ringRadius: 26
                        onClicked: sh.open(modelData)
                        transform: Translate { y: hovered ? -5 : 0; Behavior on y { NumberAnimation { duration: 300; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } } }
                        Card { glass: true; anchors.fill: parent }
                        Art { x: 20; y: 20; size: 72; source: Theme.img("app", modelData) }
                        Label { x: 20; y: 150; text: Theme.apps[modelData][0]; size: 18; font.weight: Font.Bold }
                        Muted { x: 20; y: 174; width: 150; text: Theme.apps[modelData][1]; size: 13; elide: Text.ElideRight; wrapMode: Text.NoWrap }
                    }
                }
            }
        }
    }

    // the boot stagger of the approved design
    Enter { id: e0; item: hello; time: 800 }
    Enter { id: e1; item: journey; delay: 90; time: 800 }
    Enter { id: e2; item: second; delay: 170; time: 800 }
    Enter { id: e3; item: today; delay: 250; time: 800 }
    Enter { id: onShelf; item: shelf; rise: 18; from: 0.98; time: 550 }
    readonly property int ws: M.ws
    onWsChanged: if (ws !== 0) onShelf.go(); else rest.refresh()
    Connections {
        target: sh
        function onUnlocked() { home.contentY = 0; e0.go(); e1.go(); e2.go(); e3.go() }
    }
}
