import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Settings > Backup & Restore: entry points for the two dialogs.
Flickable {
    id: page

    property BackupRestoreController controller

    contentHeight: column.implicitHeight
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

    component Hint: Text {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        font.family: Theme.fontFamilyBody
        font.pixelSize: Theme.labelLg
        color: Theme.outline
    }

    ColumnLayout {
        id: column
        width: page.width - Theme.sp3
        spacing: Theme.sp3

        SectionLabel { text: qsTr("Backup") }
        Hint {
            text: qsTr("Saves your settings, scan folders, library and covers into one ZIP file. Use it to move to a new computer or to keep a copy before big changes.")
        }
        ThemedButton {
            text: qsTr("Back up…")
            variant: "primary"
            iconName: "backup"
            onClicked: backupDialog.open()
        }

        SectionLabel { Layout.topMargin: Theme.sp5; text: qsTr("Restore") }
        Hint {
            text: qsTr("Brings back the parts you choose from a backup. They replace the current ones, and MatryoshkaV2 restarts to finish.")
        }
        ThemedButton {
            text: qsTr("Restore…")
            iconName: "refresh"
            onClicked: restoreDialog.open()
        }
    }

    BackupDialog { id: backupDialog; controller: page.controller }
    RestoreDialog { id: restoreDialog; controller: page.controller }
}
