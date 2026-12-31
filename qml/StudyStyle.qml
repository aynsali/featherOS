// The colours of one study app: each is a Material 3 tonal set of its own, in the dark and the white theme.
import QtQuick
import "."

QtObject {
    property string kind: "academic"
    readonly property bool light: Theme.light
    // primary, on primary, surface, surface container, container high, hero, on hero
    readonly property var set: kind === "ilm" ? (light ? ["#006b5e", "#ffffff", "#f4fbf8", "#e9efec", "#e3eae7", "#00382f", "#d6fff3"] : ["#82d5c3", "#003730", "#0e1513", "#1a211f", "#252b2a", "#00382f", "#d6fff3"])
                             : kind === "build" ? (light ? ["#6750a4", "#ffffff", "#fef7ff", "#f3edf7", "#ece6f0", "#2d1a63", "#eaddff"] : ["#d0bcff", "#381e72", "#141218", "#211f26", "#2b2930", "#2d1a63", "#eaddff"])
                             : (light ? ["#415f91", "#ffffff", "#f9f9ff", "#ededf4", "#e7e8ee", "#d6e3ff", "#001b3e"] : ["#adc6ff", "#102f60", "#111318", "#1d2024", "#282a2f", "#1f3055", "#d6e3ff"])
    readonly property color accent: set[0]
    readonly property color ink: set[1]
    readonly property color bg: set[2]
    readonly property color side: set[3]
    readonly property color card: set[4]
    readonly property color wait: light ? "#9a6400" : "#f3bd55"
    readonly property color good: light ? "#17794f" : "#56d39b"
    // behind the artwork: deep for the mosaic and the tower in both themes, so their colours hold
    readonly property color hero1: set[5]
    readonly property color hero2: set[5]
    readonly property color heroText: set[6]
    readonly property string display: "Roboto"
    readonly property int weight: Font.Medium
    function tone(type) { return type === "video" ? (kind === "build" ? "#43c9bc" : "#e0607c") : type === "note" ? "#d99a2e" : type === "check" ? (kind === "ilm" ? "#a586cf" : "#35b08a") : accent }
}
