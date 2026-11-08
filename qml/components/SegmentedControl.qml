import QtQuick
import QtQuick.Controls

// A row of mutually exclusive segments (Library / Media Center, Movies / Series).
// `model`: [{ label, value, icon? }]; `value` is the active one. The owner
// sets `value` itself in onActivated, so it can also persist the choice.
Rectangle {
    id: root

    property var model: []
    property string value
    property real segmentHeight: Theme.controlHeight
    property int fontSize: Theme.labelXl
    // Segment with the remote / keyboard focus ring (Media Center header); "" = none.
    property string keyFocusValue: ""

    signal activated(string value)

    implicitWidth: segments.implicitWidth + 8
    implicitHeight: segments.implicitHeight + 8
    radius: Theme.radiusLg / 2 + 2
    color: Theme.surfaceContainerLowest

    Row {
        id: segments
        anchors.centerIn: parent
        spacing: 4

        Repeater {
            model: root.model

            AbstractButton {
                id: segment
                required property var modelData
                readonly property bool active: root.value === modelData.value

                hoverEnabled: true
                focusPolicy: Qt.NoFocus
                implicitHeight: root.segmentHeight
                leftPadding: Theme.sp4
                rightPadding: Theme.sp4
                onClicked: root.activated(modelData.value)

                background: Rectangle {
                    radius: Theme.radiusMd
                    color: segment.active ? Theme.primaryContainer : segment.hovered ? Theme.p10 : "transparent"
                    border.color: Theme.focusRing
                    border.width: root.keyFocusValue === segment.modelData.value ? Theme.focusRingWidth : 0
                    Behavior on color { ColorAnimation { duration: Theme.animFast } }
                }
                contentItem: Row {
                    spacing: Theme.sp2
                    SvgIcon {
                        anchors.verticalCenter: parent.verticalCenter
                        visible: !!segment.modelData.icon
                        name: segment.modelData.icon || ""
                        size: Theme.iconSize
                        color: segment.active ? Theme.fgPrimaryContainer : Theme.fgSurfaceVariant
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: segment.modelData.label
                        font.family: Theme.fontFamilyBody
                        font.pixelSize: root.fontSize
                        font.weight: Font.DemiBold
                        color: segment.active ? Theme.fgPrimaryContainer : Theme.fgSurfaceVariant
                    }
                }
            }
        }
    }
}
