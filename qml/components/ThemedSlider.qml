import QtQuick
import QtQuick.Controls

Slider {
    id: root

    hoverEnabled: true
    implicitHeight: Theme.controlHeight

    background: Rectangle {
        x: root.leftPadding
        y: root.topPadding + root.availableHeight / 2 - height / 2
        width: root.availableWidth
        height: 4
        radius: 2
        color: Theme.surfaceContainerHighest

        Rectangle {
            width: root.visualPosition * parent.width
            height: parent.height
            radius: 2
            color: Theme.primaryContainer
        }
    }

    handle: Rectangle {
        x: root.leftPadding + root.visualPosition * (root.availableWidth - width)
        y: root.topPadding + root.availableHeight / 2 - height / 2
        width: Math.round(Theme.labelXl * 1.4)
        height: width
        radius: width / 2
        color: root.pressed ? Theme.primary : Theme.fgSurface
        border.color: Theme.primaryContainer
        border.width: 2
        scale: root.hovered || root.pressed ? 1.1 : 1.0
        Behavior on scale { NumberAnimation { duration: Theme.animFast } }
    }
}
