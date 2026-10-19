import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Yes/no question. Emits confirmed() when the user accepts.
ThemedPopup {
    id: root

    property string message
    property string confirmText: qsTr("OK")
    property bool destructive: false

    signal confirmed()

    width: Math.min(parent ? parent.width - 2 * Theme.sp8 : 480, Theme.fs(480))

    ColumnLayout {
        width: parent.width
        spacing: Theme.sp5

        Text {
            Layout.fillWidth: true
            text: root.message
            wrapMode: Text.WordWrap
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.titleMd
            color: Theme.fgSurfaceVariant
        }

        RowLayout {
            Layout.alignment: Qt.AlignRight
            spacing: Theme.sp2
            ThemedButton {
                text: qsTr("Cancel")
                variant: "ghost"
                onClicked: root.close()
            }
            ThemedButton {
                text: root.confirmText
                variant: "primary"
                onClicked: { root.close(); root.confirmed() }
            }
        }
    }
}
