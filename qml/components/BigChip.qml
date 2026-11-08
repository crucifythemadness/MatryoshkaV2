import QtQuick
import QtQuick.Controls

// Large, mouse-friendly toggle (Media Center filters, sorting, season tabs).
AbstractButton {
    id: chip

    property bool active: false
    property int fontSize: Theme.fs(16)
    property bool keyFocus: false   // remote / keyboard focus (Media Center header)

    hoverEnabled: true
    focusPolicy: Qt.NoFocus
    implicitHeight: Theme.fs(44)
    leftPadding: Theme.sp5
    rightPadding: Theme.sp5

    background: Rectangle {
        radius: height / 2
        color: chip.active ? Theme.primaryContainer : chip.hovered ? Theme.p10 : Theme.surfaceContainer
        border.width: chip.keyFocus ? Theme.focusRingWidth : 1
        border.color: chip.keyFocus ? Theme.focusRing : chip.active ? Theme.primaryContainer : Theme.outlineVariant
        Behavior on color { ColorAnimation { duration: Theme.animFast } }
    }
    contentItem: Text {
        text: chip.text
        font.family: Theme.fontFamilyBody
        font.pixelSize: chip.fontSize
        font.weight: Font.DemiBold
        color: chip.active ? Theme.fgPrimaryContainer : Theme.fgSurface
        verticalAlignment: Text.AlignVCenter
    }
}
