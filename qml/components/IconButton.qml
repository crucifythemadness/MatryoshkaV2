import QtQuick
import QtQuick.Controls

// Square icon-only button with hover highlight and tooltip.
AbstractButton {
    id: root

    property string iconName
    property string tooltip
    property color iconColor: Theme.fgSurfaceVariant
    property color hoverColor: Theme.primary
    property bool danger: false
    property int buttonSize: Theme.controlHeight

    implicitWidth: buttonSize
    implicitHeight: buttonSize
    hoverEnabled: true
    focusPolicy: Qt.NoFocus

    background: Rectangle {
        radius: Theme.radiusMd
        color: root.down ? Theme.p20 : root.hovered ? (root.danger ? Qt.rgba(1, 0.35, 0.37, 0.15) : Theme.p10) : "transparent"
        Behavior on color { ColorAnimation { duration: Theme.animFast } }
    }

    contentItem: Item {
        SvgIcon {
            anchors.centerIn: parent
            name: root.iconName
            size: Math.round(root.buttonSize * 0.5)
            color: !root.enabled ? Theme.outlineVariant
                 : root.hovered ? (root.danger ? Theme.offline : root.hoverColor)
                 : root.iconColor
        }
    }

    ToolTip.visible: hovered && tooltip.length > 0
    ToolTip.text: tooltip
    ToolTip.delay: 500
}
