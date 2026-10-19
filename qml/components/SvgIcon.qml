import QtQuick
import QtQuick.Effects

// A white line icon from resources/icons, tinted to `color`.
Item {
    id: root

    property string name
    property color color: Theme.fgSurface
    property int size: Theme.iconSize

    implicitWidth: size
    implicitHeight: size

    Image {
        id: image
        anchors.fill: parent
        source: root.name ? Theme.icon(root.name) : ""
        sourceSize: Qt.size(root.size * 2, root.size * 2)
        smooth: true
        mipmap: true
        visible: false
    }

    MultiEffect {
        anchors.fill: image
        source: image
        colorization: 1.0
        colorizationColor: root.color
        brightness: 1.0
    }
}
