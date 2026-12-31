import QtQuick
import "."

Label {
    property var st
    size: 26
    color: Theme.text
    font.family: st ? st.display : "Roboto"
    font.weight: st ? st.weight : Font.Bold
    wrapMode: Text.Wrap
}
