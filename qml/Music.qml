// The child's own songs.
import QtQuick
import "."

Item {
    MusicList { id: list; width: parent.width; height: parent.height }
    Component.onCompleted: list.load()
}
