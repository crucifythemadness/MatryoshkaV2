import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// A row of chips that never pushes its layout wider than the window: when the
// chips do not fit (small window, large font, many machines) the row scrolls
// sideways (wheel or drag) and shows a thin scroll bar below the chips.
// Children are RowLayout items, so a spacer with Layout.fillWidth works.
Flickable {
    id: root

    default property alias content: row.data
    property alias spacing: row.spacing
    readonly property bool overflowing: row.implicitWidth > width + 0.5

    implicitWidth: row.implicitWidth
    implicitHeight: row.implicitHeight + (overflowing ? bar.height + Theme.sp1 : 0)
    contentWidth: row.width
    contentHeight: height
    flickableDirection: Flickable.HorizontalFlick
    interactive: overflowing
    boundsBehavior: Flickable.StopAtBounds
    clip: true

    // Flickable only scrolls sideways on a horizontal wheel; most mice have none.
    WheelHandler {
        enabled: root.overflowing
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onWheel: (event) => {
            const delta = event.angleDelta.x !== 0 ? event.angleDelta.x : event.angleDelta.y
            root.contentX = Math.max(0, Math.min(root.contentWidth - root.width, root.contentX - delta))
        }
    }

    ScrollBar.horizontal: ScrollBar {
        id: bar
        policy: root.overflowing ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
    }

    RowLayout {
        id: row
        width: Math.max(root.width, implicitWidth)
        height: implicitHeight
        spacing: Theme.sp2
    }
}
