import QtQuick
import QtQuick.Controls

TextField {
    id: root

    implicitHeight: Theme.controlHeight
    leftPadding: Theme.sp3
    rightPadding: Theme.sp3
    font.family: Theme.fontFamilyBody
    font.pixelSize: Theme.labelXl
    color: Theme.fgSurface
    placeholderTextColor: Theme.outline
    selectionColor: Theme.primaryContainer
    selectedTextColor: Theme.fgPrimaryContainer

    background: Rectangle {
        radius: Theme.radiusMd
        color: Theme.surfaceContainerLowest
        border.width: root.activeFocus ? 2 : 1
        border.color: root.activeFocus ? Theme.primary : Theme.outlineVariant
    }
}
