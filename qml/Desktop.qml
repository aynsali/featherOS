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
            x: 22; y: M.fs ? 40 : 30    // clear of the island
            width: home.width - 44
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
                    Label { text: S.ready.length ? "You have rewards to claim." : desk.next ? "Your next lesson is ready." : "You finished every lesson."; style: Text.Raised; styleColor: "#88000000"; color: "#f2ffffff" }
                }
                Stat { title: "" + S.streak; sub: "day streak"; Gl { size: 22; name: "feather"; color: Theme.streak } }
                Stat { app: "rewards"; Price { cost: S.wallet; coinSize: 22; spacing: 12 } }
                Stat {
                    app: "rewards"; title: "Level " + S.level
                    sub: S.ready.length ? S.ready.length + " reward" + (S.ready.length === 1 ? "" : "s") + " ready" : Math.max(0, S.xp_to - S.xp) + " XP to go"
                    Item { width: 30; height: 30; Ring { width: 30; height: 30; radius_: 12; thick: 4; value: (S.xp - S.xp_from) / Math.max(1, S.xp_to - S.xp_from) } }
                }
            }

            Item {
                id: cards
                width: parent.width
                // the first view: the three cards, then a way down to the rest
                height: Math.max(330, home.height - sheet.y - hello.height - 2 * sheet.spacing - down.height - (M.fs ? 14 : 74))
                readonly property real side: Math.min(300, Math.round(width * 0.29))   // the Today card
                readonly property real flex: width - side - 2 * 14

                Card {
                    id: journey
                    glass: true
                    width: cards.flex * 1.25 / 2.25
                    height: cards.height
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 20
                        spacing: 12
                        Column {
                            spacing: 4
                            Layout.fillWidth: true
                            Label { width: parent.width; elide: Text.ElideRight; text: !desk.next ? "All done" : desk.next.subject ? Theme.kinds[desk.next.kind][1] + " · " + desk.next.subject + " · " + desk.next.chapter : desk.next.track + " · " + desk.next.mins + " min · +" + desk.next.xp + " XP"; size: 13; font.weight: Font.DemiBold; color: Theme.accent }
                            Label { width: parent.width; text: desk.next ? desk.next.title : "Well done"; size: 38; tight: -0.035; font.weight: Font.DemiBold; fontSizeMode: Text.HorizontalFit; minimumPixelSize: 22 }
                        }
                        Muted { Layout.fillWidth: true; text: S.xp + " XP. " + Math.max(0, S.xp_to - S.xp) + " more for level " + (S.level + 1) + "." }
                        Bar { Layout.fillWidth: true; value: (S.xp - S.xp_from) / Math.max(1, S.xp_to - S.xp_from) }
                        // one chip per path, so the child can go subject by subject
                        Flickable {
                            visible: desk.own
                            Layout.fillWidth: true
                            Layout.preferredHeight: 28
                            contentWidth: chips.width
                            clip: true
                            boundsBehavior: Flickable.StopAtBounds
                            Row {
                                id: chips
                                spacing: 6
                                Repeater {
                                    model: desk.paths
                                    Tap {
                                        width: word.implicitWidth + 24; height: 28
                                        onClicked: desk.pick = modelData.track
                                        Rectangle { anchors.fill: parent; radius: 14; color: desk.track === modelData.track ? Theme.accent : Theme.s2 }
                                        Label { id: word; anchors.centerIn: parent; text: modelData.name; size: 12; font.weight: Font.DemiBold; color: desk.track === modelData.track ? Theme.accentText : Theme.text }
                                    }
                                }
                            }
                        }
                        // the path of stepping stones
                        Item {
                            id: path
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            // only as many stones as fit without touching, ending near the next lesson
                            readonly property var all: (S.lessons || []).filter(function (x) { return x.track === desk.track })
                            readonly property int room: Math.max(0, Math.min(8, Math.floor(height / 27)))
                            readonly property int cur: { for (var i = 0; i < all.length; i++) if (desk.next && all[i].id === desk.next.id) return i; return all.length - 1 }
                            readonly property int first: Math.max(0, Math.min(all.length - room, cur - Math.floor(room / 2)))
                            readonly property var track: all.slice(first, first + room)
                            readonly property real stone: Math.max(22, Math.min(34, height / Math.max(1, track.length) - 4))
                            Repeater {
                                model: path.track
                                Tap {
                                    readonly property bool cur: desk.next !== null && modelData.id === desk.next.id
                                    enabled: !modelData.locked
                                    opacity: enabled ? 1 : 0.45
                                    width: 38
                                    height: path.stone
                                    x: path.width * [8, 30, 52, 74, 52, 30, 8, 30][index % 8] / 100
                                    y: (path.height - path.track.length * height) / (path.track.length + 1) * (index + 1) + index * height
                                    scale: hovered && enabled ? 1.1 : 1
                                    Behavior on scale { NumberAnimation { duration: 220; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.spring } }
                                    onClicked: sh.open("learn", modelData.id)
                                    Rectangle { visible: parent.cur; anchors.fill: parent; anchors.margins: -5; radius: height / 2; color: Theme.tint(Theme.accent, 0.3) }
                                    Rectangle { y: 4; width: parent.width; height: parent.height; radius: height / 2; color: Theme.light ? "#2a000000" : "#73000000" }
                                    Rectangle {
                                        anchors.fill: parent
                                        radius: height / 2
                                        color: parent.cur ? Theme.accent : modelData.done ? Qt.tint(Theme.frame, Theme.tint(Theme.accent, 0.6)) : Theme.s2
                                    }
                                    Gl { visible: modelData.done || modelData.locked; anchors.centerIn: parent; size: 15; name: modelData.done ? "check" : "lock"; color: modelData.done ? "#ffffff" : Theme.text }
                                    Label { visible: !modelData.done && !modelData.locked; anchors.centerIn: parent; text: path.first + index + 1; font.weight: Font.Bold; color: parent.cur ? Theme.accentText : Theme.text }
                                }
                            }
                        }
                        Row {
                            spacing: 12
                            Cta { visible: desk.next !== null; label: desk.next && desk.next.video && !desk.next.class_done ? "Watch class" : "Start lesson"; onClicked: sh.open("learn", desk.next.id) }
                            Cta { ghost: true; label: S.ready.length ? "Claim coins" : "All lessons"; onClicked: S.ready.length ? Theme.claim() : sh.open("learn") }
                        }
                    }
                }

                Card {
                    id: quests
                    glass: true
                    x: cards.flex * 1.25 / 2.25 + 14
                    width: cards.flex / 2.25
                    height: cards.height
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 20
                        spacing: 12
                        RowLayout {
                            Label { Layout.fillWidth: true; text: "Today's quests"; size: 16; font.weight: Font.DemiBold }
                            Cta { small: true; ghost: true; label: "Arena"; onClicked: sh.open("arena") }
                        }
                        Scroll {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Repeater {
                                model: S.daily_quests
                                Rectangle {
                                    width: parent.width
                                    height: 52
                                    radius: 18
                                    color: Theme.s2
                                    Label { x: 12; y: 9; width: parent.width - 56; text: modelData.title; font.weight: Font.DemiBold; elide: Text.ElideRight; fontSizeMode: Text.HorizontalFit; minimumPixelSize: 12 }
                                    Bar { x: 12; y: 37; width: parent.width - 78; value: modelData.have / modelData.need }
                                    Gl { visible: modelData.done; anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter; name: "check"; color: Theme.accent }
                                    Muted { visible: !modelData.done; anchors.right: parent.right; anchors.rightMargin: 14; anchors.verticalCenter: parent.verticalCenter; text: modelData.have + "/" + modelData.need }
                                }
                            }
                            Muted { width: parent.width; text: S.big_chest ? "All three done. A gold coin is in your chest." : "Each gives 2 silver. All three give 1 gold." }
                            Label { text: "From your parent"; size: 16; font.weight: Font.DemiBold }
                            Repeater {
                                id: parentQuests
                                model: (S.quests || []).filter(function (q) { return q.status !== "done" }).slice(0, 3)
                                Rectangle {
                                    width: parent.width
                                    height: info.height + 20
                                    radius: 18
                                    color: Theme.s2
                                    Column {
                                        id: info
                                        x: 12; y: 10
                                        width: parent.width - 100
                                        Label { width: parent.width; text: modelData.title; font.weight: Font.DemiBold; wrapMode: Text.Wrap }
                                        Muted { width: parent.width; text: (modelData.detail ? modelData.detail + " · " : "") + "+" + modelData.xp + " XP" }
                                    }
                                    Cta { visible: modelData.status === "open"; small: true; label: "Done"; anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter; onClicked: Theme.act("quest_done", {id: modelData.id}) }
                                    Muted { visible: modelData.status !== "open"; anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter; text: "Waiting" }
                                }
                            }
                            Muted { visible: parentQuests.count === 0; text: "Nothing right now." }
                        }
                    }
                }

                Card {
                    id: today
                    glass: true
                    x: cards.width - width
                    width: cards.side
                    height: cards.height
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 20
                        spacing: 10
                        RowLayout {
                            Label { Layout.fillWidth: true; text: "Today"; size: 16; font.weight: Font.DemiBold }
                            Muted { text: Theme.hm(desk.remaining) + " left"; wrapMode: Text.NoWrap }
                        }
                        Item {
                            id: rings
                            Layout.fillWidth: true
                            Layout.preferredHeight: side
                            readonly property real side: Math.max(80, Math.min(210, cards.height - 140, width))
                            Item {
                                width: 200
                                height: 200
                                anchors.centerIn: parent
                                scale: rings.side / 200
                                Ring { radius_: 86; colour: Theme.lesson; value: S.today_xp / S.goal_xp }
                                Ring { radius_: 66; colour: Theme.ringLessons; value: S.today_lessons }
                                Ring { radius_: 46; colour: Theme.ringReading; value: S.read ? 1 : 0 }
                            }
                        }
                        RowLayout {
                            Repeater {
                                model: [[Theme.lesson, S.today_xp + "/" + S.goal_xp, "XP"], [Theme.ringLessons, Math.min(1, S.today_lessons) + "/1", "Lesson"], [Theme.ringReading, (S.read ? 1 : 0) + "/1", "Reading"]]
                                Column {
                                    Layout.fillWidth: true
                                    Layout.preferredWidth: 80
                                    Label { anchors.horizontalCenter: parent.horizontalCenter; text: modelData[1]; size: 17; font.weight: Font.Bold; color: modelData[0] }
                                    Muted { anchors.horizontalCenter: parent.horizontalCenter; text: modelData[2]; size: 12 }
                                }
                            }
                        }
                        Item { Layout.fillHeight: true }
                    }
                }
            }
            Tap {
                id: down
                anchors.horizontalCenter: parent.horizontalCenter
                width: hint.width + 44; height: 26
                readonly property bool below: home.contentY > 40
                onClicked: home.to(below ? 0 : sheet.y + rest.y - 56)    // the apps, just under the island
                Rectangle { anchors.fill: parent; radius: 13; color: Theme.tint(Theme.frame, 0.72) }
                Gl { x: 12; anchors.verticalCenter: parent.verticalCenter; size: 14; name: "down"; rotation: down.below ? 180 : 0 }
                Label { id: hint; x: 30; anchors.verticalCenter: parent.verticalCenter; text: down.below ? "Back to the top" : "Apps and screen time"; size: 12; font.weight: Font.DemiBold }
            }
            // the rest starts past the bottom of the screen, so nothing peeks out from behind the dock
            Item { width: 1; height: M.fs ? 14 : 74 }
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
    Enter { id: e2; item: quests; delay: 170; time: 800 }
    Enter { id: e3; item: today; delay: 250; time: 800 }
    Enter { id: onShelf; item: shelf; rise: 18; from: 0.98; time: 550 }
    readonly property int ws: M.ws
    onWsChanged: if (ws !== 0) onShelf.go(); else rest.refresh()
    Connections {
        target: sh
        function onUnlocked() { home.contentY = 0; e0.go(); e1.go(); e2.go(); e3.go() }
    }
}
