import QtQuick
import QtQuick.Layouts

// Gives a drive a friendly name ("Black WD 4TB"). Empty = use the label.
ThemedPopup {
    id: root

    property string volumeId
    property string volumeLabel

    signal renamed(string volumeId, string name)

    function openFor(id, currentName, label) {
        volumeId = id
        volumeLabel = label
        nameField.text = currentName
        open()
        nameField.forceActiveFocus()
        nameField.selectAll()
    }

    function accept() {
        renamed(volumeId, nameField.text.trim())
        close()
    }

    title: qsTr("Rename drive")
    width: Theme.fs(460)

    ColumnLayout {
        width: parent.width
        spacing: Theme.sp4

        Text {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("Choose a name you recognise, e.g. \"Black WD 4TB\". Search results show it when the drive is offline.")
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.labelXl
            color: Theme.fgSurfaceVariant
        }
        ThemedTextField {
            id: nameField
            Layout.fillWidth: true
            placeholderText: root.volumeLabel.length > 0 ? root.volumeLabel : qsTr("Drive name")
            onAccepted: root.accept()
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("Drive ID: %1").arg(root.volumeId)
            font.family: Theme.fontFamilyMono
            font.pixelSize: Theme.monoSm
            color: Theme.outline
            elide: Text.ElideRight
        }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            spacing: Theme.sp2
            ThemedButton { text: qsTr("Cancel"); variant: "ghost"; onClicked: root.close() }
            ThemedButton { text: qsTr("Save"); variant: "primary"; onClicked: root.accept() }
        }
    }
}
