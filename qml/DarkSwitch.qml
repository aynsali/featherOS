// The design's two appearances. The choice is kept with the wallpaper.
SwitchRow {
    label: "Dark theme"
    hint: "Turn off for the white theme"
    on: S.mode !== "light"
    onClicked: Theme.act("mode", {mode: S.mode === "light" ? "dark" : "light"})
}
