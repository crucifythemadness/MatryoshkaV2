import QtQuick
import QtQuick.Controls

// Text button in three variants: "primary" (filled), "secondary" (tonal),
// "ghost" (text only). Optional leading icon.
Button {
    id: root

    property string variant: "secondary"
    property string iconName
    // Ring of the remote focus (the Library's "Scan all" reached with Tab).
    property bool keyFocus: false

    readonly property color fillColor: variant === "primary" ? Theme.primaryContainer
                                     : variant === "secondary" ? Theme.surfaceContainerHighest
                                     : "transparent"
    readonly property color textColor: variant === "primary" ? Theme.fgPrimaryContainer
                                     : variant === "secondary" ? Theme.fgSurface
                                     : Theme.primary

    implicitHeight: Theme.controlHeight
    leftPadding: Theme.sp4
    rightPadding: Theme.sp4
    hoverEnabled: true
    font.family: Theme.fontFamilyBody
    font.pixelSize: Theme.labelXl
    font.weight: Font.DemiBold

    background: Rectangle {
        radius: Theme.radiusMd
        color: root.fillColor
        opacity: root.enabled ? 1 : 0.4
        border.color: Theme.focusRing
        border.width: root.keyFocus ? Theme.focusRingWidthSm : 0
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: root.variant === "primary" ? "white" : Theme.primary
            opacity: root.down ? 0.18 : root.hovered ? 0.10 : 0
            Behavior on opacity { NumberAnimation { duration: Theme.animFast } }
        }
    }

    contentItem: Row {
        spacing: Theme.sp2
        opacity: root.enabled ? 1 : 0.5
        SvgIcon {
            visible: root.iconName.length > 0
            name: root.iconName
            size: Math.round(root.font.pixelSize * 1.3)
            color: root.textColor
            anchors.verticalCenter: parent.verticalCenter
        }
        Text {
            text: root.text
            font: root.font
            color: root.textColor
            anchors.verticalCenter: parent.verticalCenter
        }
    }
}
