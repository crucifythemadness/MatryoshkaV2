import QtQuick

// Thin determinate progress bar (value 0..1), styled like the scan progress.
Rectangle {
    id: root

    property real value: 0

    implicitHeight: 4
    radius: 2
    color: Theme.surfaceContainerHighest
    clip: true

    Rectangle {
        width: root.width * Math.max(0, Math.min(1, root.value))
        height: parent.height
        radius: parent.radius
        color: Theme.primary
        Behavior on width { NumberAnimation { duration: Theme.animFast } }
    }
}
