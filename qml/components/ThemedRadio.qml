import QtQuick
import QtQuick.Controls

RadioButton {
    id: root

    hoverEnabled: true
    spacing: Theme.sp3
    font.family: Theme.fontFamilyBody
    font.pixelSize: Theme.labelXl

    indicator: Rectangle {
        implicitWidth: Math.round(Theme.labelXl * 1.5)
        implicitHeight: implicitWidth
        x: root.leftPadding
        y: (root.height - height) / 2
        radius: width / 2
        color: "transparent"
        border.width: 2
        border.color: root.checked ? Theme.primary : root.hovered ? Theme.fgSurfaceVariant : Theme.outline

        Rectangle {
            anchors.centerIn: parent
            width: parent.width * 0.5
            height: width
            radius: width / 2
            color: Theme.primary
            visible: root.checked
        }
    }

    contentItem: Text {
        leftPadding: root.indicator.width + root.spacing
        text: root.text
        font: root.font
        color: Theme.fgSurface
        verticalAlignment: Text.AlignVCenter
    }
}
