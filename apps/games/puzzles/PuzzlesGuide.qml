// How to play: three small boards, each with one sentence. They are the real boards, so they always look the same.
import QtQuick
import FeatherUI 1.0

FocusScope {
    id: guide
    property var game: null
    readonly property var pages: ({
        nests: {board: "PuzzleNests.qml", keys: "Click once to rule a square out, twice for an egg. Right-click puts an egg at once. Pull across squares to rule out several. The arrow keys with 1 and 2 work too.", steps: [
            {text: "Put one egg in every row, every column and every colour.", puzzle: {n: 4, region: [0, 0, 1, 1, 2, 0, 1, 1, 2, 2, 3, 3, 2, 2, 3, 3]}, cells: [0, 2, 0, 0, 0, 0, 0, 2, 2, 0, 0, 0, 0, 0, 2, 0]},
            {text: "Eggs never touch, not even at a corner. These two crack.", puzzle: {n: 4, region: [0, 0, 1, 1, 2, 0, 1, 1, 2, 2, 3, 3, 2, 2, 3, 3]}, cells: [0, 2, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0], bad: {1: true, 6: true}},
            {text: "Twigs mark squares where no egg can be. They help you think.", puzzle: {n: 4, region: [0, 0, 1, 1, 2, 0, 1, 1, 2, 2, 3, 3, 2, 2, 3, 3]}, cells: [1, 2, 1, 1, 1, 1, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0]}]},
        daynight: {board: "PuzzleSky.qml", keys: "Click once for a sun, twice for a moon. Right-click puts a moon at once. A white dot marks squares that stay. The arrow keys with 1 and 2 work too.", steps: [
            {text: "Every row and column has three suns and three moons.", puzzle: {n: 6, rows: 2, given: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], links: []}, cells: [1, 2, 1, 1, 2, 2, 2, 1, 1, 2, 1, 2]},
            {text: "Never three alike side by side, across or down.", puzzle: {n: 4, rows: 2, given: [0, 0, 0, 0, 0, 0, 0, 0], links: []}, cells: [1, 1, 1, 2, 2, 2, 1, 2], bad: {0: true, 1: true, 2: true}},
            {text: "= joins two that are alike, × two that are different.", puzzle: {n: 3, rows: 2, given: [0, 0, 0, 0, 0, 0], links: [[0, 1, true], [2, 5, false]]}, cells: [2, 2, 1, 0, 0, 2]}]},
        flight: {board: "PuzzleFlight.qml", keys: "Press on the bird and pull it along, or use the arrow keys. Pull back to undo.", steps: [
            {text: "Start at 1 and pull the bird from square to square.", puzzle: {n: 4, marks: {0: 1, 6: 2, 12: 3}, walls: [], count: 3}, trail: [0, 1, 2, 3]},
            {text: "Pass the numbers in order, and fill every square.", puzzle: {n: 4, marks: {0: 1, 6: 2, 12: 3}, walls: [], count: 3}, trail: [0, 4, 5, 1, 2, 3, 7, 6, 10, 11, 15, 14, 13, 9, 8, 12]},
            {text: "Clouds close the way. Fly around them.", puzzle: {n: 4, marks: {4: 1, 7: 2}, walls: [[5, 6], [1, 2]], count: 2}, trail: [4, 5, 9, 10, 6]}]}})
    readonly property var page: game && pages[game.open] ? pages[game.open] : pages.nests
    Keys.onPressed: function (e) { if (e.key === Qt.Key_Return || e.key === Qt.Key_Enter || e.key === Qt.Key_Space || e.key === Qt.Key_Escape) { e.accepted = true; guide.game.guide = false } }

    Item {   // round only at the window's lower corners
        anchors.fill: parent; clip: true
        Rectangle { y: -16; width: parent.width; height: parent.height + 16; color: Theme.light ? "#99283548" : "#b3000000"; radius: 16 }
    }
    MouseArea { anchors.fill: parent; hoverEnabled: true; onClicked: guide.game.guide = false }
    Rectangle {
        id: sheet
        anchors.centerIn: parent
        width: Math.min(820, parent.width - 40); height: words.height + 52; radius: 32; color: Theme.s2
        MouseArea { anchors.fill: parent }
        NumberAnimation on scale { running: !Reward.calm; from: 0.95; to: 1; duration: 200; easing.type: Easing.OutCubic }
        Column {
            id: words
            x: 28; y: 26; width: parent.width - 56; spacing: 20
            Row {
                spacing: 14
                Rectangle { width: 48; height: 48; radius: 24; color: "#ffffff"; PuzzlePic { anchors.centerIn: parent; size: 46; name: guide.game ? "logo-" + guide.game.kind.id : "" } }
                Label { anchors.verticalCenter: parent.verticalCenter; text: guide.game ? "How to play " + guide.game.kind.title : ""; size: 23; font.weight: Font.Bold }
            }
            Row {
                spacing: 24
                Repeater {
                    model: guide.page.steps
                    Column {
                        id: one
                        required property var modelData
                        width: (words.width - 48) / 3; spacing: 12
                        QtObject {   // stands in for the game: a board that only shows
                            id: still
                            property var puzzle: one.modelData.puzzle
                            property var cells: one.modelData.cells || []
                            property var trail: one.modelData.trail || []
                            property var bad: one.modelData.bad || ({})
                            property var hint: null
                            property int refused: -1
                            property bool won: false
                        }
                        Item {
                            width: parent.width; height: Math.min(196, parent.width)
                            Loader {
                                id: small
                                readonly property int rows: one.modelData.puzzle.rows || one.modelData.puzzle.n
                                width: Math.min(parent.width, parent.height * one.modelData.puzzle.n / rows, one.modelData.puzzle.n * 64); height: width
                                x: Math.round((parent.width - width) / 2); y: Math.round((parent.height - width * rows / one.modelData.puzzle.n) / 2)
                                source: guide.page.board
                                onLoaded: { item.width = Qt.binding(function () { return small.width }); item.height = Qt.binding(function () { return small.height }); item.pad = 5; item.game = still }
                            }
                        }
                        Label { width: parent.width; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter; lineHeight: 1.18; text: one.modelData.text; size: 14.5; font.weight: Font.Medium }
                    }
                }
            }
            Muted { width: parent.width; horizontalAlignment: Text.AlignHCenter; text: guide.page.keys; size: 13 }
            GameButton { anchors.horizontalCenter: parent.horizontalCenter; implicitWidth: 200; meaning: "xp"; icon: "check"; label: "Got it"; onClicked: guide.game.guide = false }
        }
    }
}
