import QtQuick
import QtQuick.Effects

// A movie poster: the cached TMDB cover if there is one, otherwise (and while
// it loads) the generated PosterPlaceholder. Both have the same rounded corners.
Item {
    id: root

    property url source
    property string title
    property int year: 0
    property bool compact: false

    readonly property bool hasImage: image.status === Image.Ready

    PosterPlaceholder {
        anchors.fill: parent
        visible: !root.hasImage
        title: root.title
        year: root.year
        compact: root.compact
    }

    Image {
        id: image
        anchors.fill: parent
        source: root.source
        visible: false            // drawn through the rounded mask below
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        smooth: true
        mipmap: true
        // Decode at display size (x2 for HiDPI), not the full w500/w780 file.
        sourceSize: Qt.size(Math.max(1, root.width * 2), Math.max(1, root.height * 2))
    }

    Item {
        id: mask
        anchors.fill: parent
        visible: false
        layer.enabled: true
        Rectangle { anchors.fill: parent; radius: Theme.radiusLg; color: "black" }
    }

    MultiEffect {
        anchors.fill: parent
        visible: root.hasImage
        source: image
        maskEnabled: true
        maskSource: mask
    }
}
