import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

// Left panel of Library mode: the scan folders with drive status.
Rectangle {
    id: root

    property FoldersModel model
    property LibraryModel library
    property ScanController scanner

    signal notify(string message, bool isError)
    signal wakeRequested(string volumeId)

    // Re-map: pick the new location -> check a few files there (background)
    // -> apply, or ask first if none of them was found.
    property url remapTarget
    property bool remapPending: false

    function startRemap(row, volumeId, relativePath, path) {
        remapPicker.row = row
        remapPicker.volumeId = volumeId
        remapPicker.relativePath = relativePath
        remapPicker.oldPath = path
        remapPicker.open()
    }

    function applyRemap() {
        const error = model.remapFolder(remapPicker.row, remapTarget)
        if (error.length > 0)
            notify(error, true)
    }

    Connections {
        target: root.library
        function onRemapChecked(found, checked) {
            if (!root.remapPending)
                return
            root.remapPending = false
            if (checked > 0 && found === 0) {
                remapConfirm.message = qsTr("None of %n checked file(s) of this folder was found at the new location.\n\nRe-map anyway? The movies and episodes keep their play counts and TMDB matches, but show as missing until they are there.", "", checked)
                remapConfirm.open()
            } else {
                root.applyRemap()
            }
        }
        function onFolderRemapDone(remapped, merged, volumeName) {
            let text = remapped > 0 ? qsTr("Re-mapped: %n file(s) now on \"%1\".", "", remapped).arg(volumeName)
                                    : qsTr("Folder re-mapped.")
            if (merged > 0)
                text += " " + qsTr("%n duplicate(s) merged.", "", merged)
            root.notify(text, false)
        }
    }

    color: Theme.surfaceContainerLow

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.sp4
        spacing: Theme.sp3

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp2
            SectionLabel {
                Layout.fillWidth: true
                text: qsTr("Scan folders")
            }
            Text {
                visible: root.model.count > 0
                text: qsTr("%1 / %2 online").arg(root.model.onlineCount).arg(root.model.count)
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.monoMd
                color: root.model.onlineCount === root.model.count ? Theme.online : Theme.tertiary
            }
            IconButton {
                iconName: "refresh"
                tooltip: qsTr("Check drives now")
                buttonSize: Theme.fs(28)
                onClicked: root.model.refresh()
            }
        }

        ThemedButton {
            Layout.fillWidth: true
            variant: "primary"
            iconName: "add"
            text: qsTr("Add folder…")
            onClicked: folderDialog.open()
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: Theme.sp2
            model: root.model
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            delegate: FolderRow {
                width: list.width
                stats: root.library.revision >= 0 ? root.library.folderStats(volumeId, relativePath)
                                                  : ({ count: 0, bytes: 0 })
                scanning: root.scanner.scanning
                onRescanRequested: root.scanner.scanFolder(volumeId, relativePath)
                onRenameRequested: renameDialog.openFor(volumeId, userName, volumeLabel)
                onRemapRequested: root.startRemap(index, volumeId, relativePath, path)
                onWakeRequested: root.wakeRequested(volumeId)
                onRemoveRequested: {
                    removeDialog.row = index
                    removeDialog.message = qsTr("Remove \"%1\" from the scan folders?\n\nIts movies and episodes are removed from the library. The files on the drive are not touched.").arg(path)
                    removeDialog.open()
                }
            }

            EmptyState {
                anchors.centerIn: parent
                width: list.width - 2 * Theme.sp3
                visible: list.count === 0
                iconName: "folder"
                title: qsTr("No folders yet")
                text: qsTr("Click \"Add folder…\" and choose where your movies and series are.")
            }
        }

        LibraryStatsCard {
            Layout.fillWidth: true
            visible: root.library.totalCount > 0
            library: root.library
        }
    }

    FolderDialog {
        id: folderDialog
        title: qsTr("Choose a folder with movies or series")
        onAccepted: {
            const error = root.model.addFolder(selectedFolder)
            root.notify(error.length > 0 ? error : qsTr("Folder added – press \"Scan all\" to read it."),
                        error.length > 0)
        }
    }

    FolderDialog {
        id: remapPicker
        property int row: -1
        property string volumeId
        property string relativePath
        property string oldPath
        title: qsTr("New location of \"%1\"").arg(oldPath)
        onAccepted: {
            root.remapTarget = selectedFolder
            root.remapPending = true
            root.library.checkRemap(volumeId, relativePath, selectedFolder)
        }
    }

    ConfirmDialog {
        id: remapConfirm
        title: qsTr("Re-map scan folder")
        confirmText: qsTr("Re-map anyway")
        onConfirmed: root.applyRemap()
    }

    RenameVolumeDialog {
        id: renameDialog
        onRenamed: (volumeId, name) => root.model.renameVolume(volumeId, name)
    }

    ConfirmDialog {
        id: removeDialog
        property int row: -1
        title: qsTr("Remove scan folder")
        confirmText: qsTr("Remove")
        destructive: true
        onConfirmed: root.model.removeFolder(row)
    }
}
