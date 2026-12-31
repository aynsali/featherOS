import QtQuick
import "."

Art {
    property string name
    property color color: Theme.text
    source: Theme.img("gl", name, Theme.hex(color))
}
