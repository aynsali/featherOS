// Full screen: the shelf hides until the pointer reaches the bottom edge.
SwitchRow {
    label: "Full screen"
    hint: "Hide the shelf · Super+F"
    on: M.fsUser
    onClicked: sh.fullscreen()
}
