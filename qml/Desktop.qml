// The desktop: the wallpaper with the child's widgets on the first desk, and that desk's apps on the others.
import QtQuick
import "."

Rectangle {
    id: desk
    color: Theme.frame

    // the old picture stays until the new one is ready, then they cross-fade
    Image { id: under; anchors.fill: parent }
    Image {
        id: over
        anchors.fill: parent
        source: width > 0 ? Theme.img("wall", S.wall, "0") + (Theme.light ? "/daylight" : "/shade") : ""
        sourceSize: Qt.size(width, height)
        onSourceChanged: { opacity = 0; fade.restart() }
        NumberAnimation { id: fade; target: over; property: "opacity"; from: 0; to: 1; duration: 300; onFinished: under.source = over.source }
    }

    Flickable {
        id: home
        visible: M.ws === 0
        anchors.fill: parent
        anchors.bottomMargin: M.fsUser ? 0 : 52
        clip: true
        contentHeight: Math.max(first.height, second.height, third.height) + 48
        boundsBehavior: Flickable.StopAtBounds
        readonly property int cell: Math.min(360, Math.floor((width - 48 - 32) / 3))

        Column {
            id: first
            x: 24; y: 24; width: home.cell; spacing: 12
            Column {
                width: parent.width
                Label {
                    width: parent.width; elide: Text.ElideRight
                    text: { var h = new Date(M.now * 1000).getHours(); return "Good " + (h < 12 ? "morning" : h < 17 ? "afternoon" : "evening") + (M.userName ? ", " + M.userName : "") }
                    size: 28; font.weight: Font.Medium; style: Text.Raised; styleColor: "#66000000"; color: "#ffffff"
                }
                Label { text: Theme.date(M.now, "dddd d MMMM"); size: 14; style: Text.Raised; styleColor: "#88000000"; color: "#f2ffffff" }
            }
            UpNext { width: parent.width }
            MediaWidget { width: parent.width }
        }
        Column {
            id: second
            x: first.x + home.cell + 16; y: 24; width: home.cell; spacing: 12
            TodayWidget { width: parent.width }
            WeekWidget { width: parent.width }
        }
        Column {
            id: third
            x: second.x + home.cell + 16; y: 24; width: home.cell; spacing: 12
            LevelWidget { width: parent.width }
            QuestsWidget { width: parent.width }
        }
    }

    // ---------- the other desks ----------
    Column {
        visible: M.ws !== 0
        anchors.centerIn: parent
        anchors.verticalCenterOffset: -30
        spacing: 24
        Label { anchors.horizontalCenter: parent.horizontalCenter; text: Theme.spaces[M.ws][1]; size: 32; font.weight: Font.Medium; style: Text.Raised; styleColor: "#66000000"; color: "#ffffff" }
        Flow {
            readonly property int count: Theme.shelves[M.ws].length
            width: Math.min(desk.width - 40, count * 156 + Math.max(0, count - 1) * 12)
            spacing: 12
            Repeater {
                model: Theme.shelves[M.ws]
                Tap {
                    width: 156; height: 148; ringRadius: 24
                    onClicked: sh.open(modelData)
                    Rectangle { anchors.fill: parent; radius: 24; color: parent.hovered ? Theme.s3 : Theme.s1 }
                    Art { y: 22; anchors.horizontalCenter: parent.horizontalCenter; size: 64; source: Theme.img("app", modelData) }
                    Label { x: 8; y: 100; width: parent.width - 16; horizontalAlignment: Text.AlignHCenter; text: Theme.apps[modelData][0]; size: 15; font.weight: Font.Medium }
                    Muted { x: 8; y: 121; width: parent.width - 16; horizontalAlignment: Text.AlignHCenter; text: Theme.apps[modelData][1]; size: 11; elide: Text.ElideRight; wrapMode: Text.NoWrap }
                }
            }
        }
    }
}
