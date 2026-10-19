import QtQuick

// Thin used/total bar; turns orange above 90 % usage.
Rectangle {
    id: root

    property real totalBytes: -1
    property real freeBytes: -1
    readonly property real usedFraction: totalBytes > 0 ? Math.min(1, (totalBytes - freeBytes) / totalBytes) : 0

    implicitHeight: 4
    radius: height / 2
    color: Theme.surfaceContainerHighest
    visible: totalBytes > 0

    Rectangle {
        width: parent.width * root.usedFraction
        height: parent.height
        radius: parent.radius
        color: root.usedFraction > 0.9 ? Theme.tertiary : Theme.secondaryContainer
    }
}
