import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Modal dialog frame: title bar with close button, content below.
// Children are placed in the content area.
Popup {
    id: root

    property string title
    default property alias content: contentArea.data

    parent: Overlay.overlay
    anchors.centerIn: parent
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.CloseOnEscape

    Overlay.modal: Rectangle { color: Theme.scrim }

    background: Rectangle {
        color: Theme.surfaceContainer
        radius: Theme.radiusLg
        border.color: Theme.outlineVariant
        border.width: 1
        // Ends every press inside the dialog here. Pointer handlers (TapHandler)
        // in the content only grab passively; without this their press travels
        // on to the view behind the dialog and selects a movie there.
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons }
    }

    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.animNormal }
        NumberAnimation { property: "scale"; from: 0.96; to: 1; duration: Theme.animNormal; easing.type: Easing.OutCubic }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.animFast }
    }

    contentItem: ColumnLayout {
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.topBarHeight
            Layout.leftMargin: Theme.sp5
            Layout.rightMargin: Theme.sp2

            Text {
                Layout.fillWidth: true
                text: root.title
                font.family: Theme.fontFamilyHeadline
                font.pixelSize: Theme.headlineSm
                font.weight: Font.Bold
                color: Theme.fgSurface
                elide: Text.ElideRight
            }
            IconButton {
                iconName: "close"
                tooltip: qsTr("Close")
                onClicked: root.close()
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.outlineVariant }

        Item {
            id: contentArea
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: Theme.sp5
            implicitWidth: childrenRect.width
            implicitHeight: childrenRect.height
        }
    }
}
