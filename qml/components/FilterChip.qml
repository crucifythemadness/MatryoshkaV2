import QtQuick
import QtQuick.Controls

// Toggleable filter chip ("4K", "HEVC", "Online", ...).
AbstractButton {
    id: root

    checkable: true
    hoverEnabled: true
    focusPolicy: Qt.NoFocus
    implicitHeight: Theme.fs(28)
    leftPadding: Theme.sp3
    rightPadding: Theme.sp3

    background: Rectangle {
        radius: height / 2
        color: root.checked ? Theme.p20 : root.hovered ? Theme.p05 : "transparent"
        border.width: 1
        border.color: root.checked ? Theme.primary : Theme.outlineVariant
        Behavior on color { ColorAnimation { duration: Theme.animFast } }
    }

    contentItem: Text {
        text: root.text
        font.family: Theme.fontFamilyBody
        font.pixelSize: Theme.labelLg
        font.weight: root.checked ? Font.DemiBold : Font.Normal
        color: root.checked ? Theme.primary : Theme.fgSurfaceVariant
        verticalAlignment: Text.AlignVCenter
    }
}
