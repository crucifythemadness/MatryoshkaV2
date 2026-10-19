import QtQuick
import QtQuick.Controls

Switch {
    id: root

    hoverEnabled: true
    spacing: Theme.sp3
    font.family: Theme.fontFamilyBody
    font.pixelSize: Theme.labelXl

    indicator: Rectangle {
        implicitWidth: Math.round(Theme.labelXl * 3.2)
        implicitHeight: Math.round(Theme.labelXl * 1.7)
        x: root.leftPadding
        y: (root.height - height) / 2
        radius: height / 2
        color: root.checked ? Theme.primaryContainer : Theme.surfaceContainerHighest
        border.color: root.checked ? Theme.primaryContainer : Theme.outline
        border.width: 1
        Behavior on color { ColorAnimation { duration: Theme.animFast } }

        Rectangle {
            readonly property int pad: 3
            width: parent.height - 2 * pad
            height: width
            radius: width / 2
            y: pad
            x: root.checked ? parent.width - width - pad : pad
            color: root.checked ? Theme.fgPrimaryContainer : Theme.outline
            Behavior on x { NumberAnimation { duration: Theme.animFast; easing.type: Easing.OutCubic } }
        }
    }

    contentItem: Text {
        leftPadding: root.indicator.width + root.spacing
        text: root.text
        font: root.font
        color: Theme.fgSurface
        verticalAlignment: Text.AlignVCenter
        wrapMode: Text.WordWrap
    }
}
