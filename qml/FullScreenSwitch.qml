// Full screen: the thin border goes, the corners stay round.
SwitchRow {
    label: "Full screen"
    hint: "Hide the border · Super+F"
    on: M.fs
    onClicked: sh.fullscreen()
}
