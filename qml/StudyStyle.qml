// The colours and display type of one study app, in the dark and the white theme.
import QtQuick
import "."

QtObject {
    property string kind: "academic"
    readonly property bool light: Theme.light
    readonly property color accent: kind === "ilm" ? (light ? "#0c7a60" : "#4ad3ab") : kind === "build" ? (light ? "#6440e0" : "#a991ff") : (light ? "#2b5bd7" : "#7ea2ff")
    readonly property color ink: light ? "#ffffff" : kind === "ilm" ? "#03201a" : kind === "build" ? "#160a42" : "#081433"
    readonly property color bg: kind === "ilm" ? (light ? "#edf4f1" : "#07120f") : kind === "build" ? (light ? "#f2f0fa" : "#0f0d1a") : (light ? "#eef1f8" : "#0d111c")
    readonly property color side: kind === "ilm" ? (light ? "#e0ede8" : "#0b1a16") : kind === "build" ? (light ? "#e9e5f7" : "#151226") : (light ? "#e4e8f3" : "#121827")
    readonly property color card: light ? "#ffffff" : kind === "ilm" ? "#11251f" : kind === "build" ? "#1e1a33" : "#1a2132"
    readonly property color wait: light ? "#9a6400" : "#f3bd55"
    readonly property color good: light ? "#17794f" : "#56d39b"
    // behind the artwork: deep for the mosaic and the tower in both themes, so their colours hold
    readonly property color hero1: kind === "ilm" ? (light ? "#0d3b32" : "#0e342b") : kind === "build" ? (light ? "#2a2060" : "#241b55") : (light ? "#dfe6f8" : "#1b2644")
    readonly property color hero2: kind === "ilm" ? (light ? "#09261f" : "#081c17") : kind === "build" ? (light ? "#1b1442" : "#140f33") : (light ? "#f7f9ff" : "#121a30")
    readonly property color heroText: kind === "academic" ? Theme.text : "#f4f5fb"
    readonly property string display: kind === "ilm" ? "Marcellus" : kind === "build" ? "Bricolage Grotesque" : "Literata"
    readonly property int weight: kind === "ilm" ? Font.Normal : Font.Bold
    function tone(type) { return type === "video" ? (kind === "build" ? "#43c9bc" : "#e0607c") : type === "note" ? "#d99a2e" : type === "check" ? (kind === "ilm" ? "#a586cf" : "#35b08a") : accent }
}
