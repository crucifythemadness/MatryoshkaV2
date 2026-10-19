import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

// Backup: choose the parts, choose the ZIP file, watch the progress.
// Every part is on by default; covers can be left out to keep the file small
// (they are downloaded again from TMDB).
ThemedPopup {
    id: root

    property BackupRestoreController controller
    property string resultText
    property bool resultOk: false

    readonly property var parts: [
        { key: "settings", label: qsTr("Settings"), hint: qsTr("All options, window and panel sizes, player and TMDB settings (incl. your TMDB key)") },
        { key: "folders", label: qsTr("Scan folders and drives"), hint: qsTr("The folders to scan and the names you gave your drives") },
        { key: "library", label: qsTr("Library"), hint: qsTr("All movies with media info, play counts and TMDB matches") },
        { key: "covers", label: qsTr("Covers and TMDB data"), hint: qsTr("Posters, backdrops, plots and cast") }
    ]
    property var chosen: ({ settings: true, folders: true, library: true, covers: true })
    readonly property var chosenKeys: parts.map(p => p.key).filter(k => chosen[k])

    title: qsTr("Back up MatryoshkaV2")
    width: Math.min(Theme.fs(560), parent ? parent.width - 2 * Theme.sp8 : Theme.fs(560))
    closePolicy: controller && controller.busy ? Popup.NoAutoClose : Popup.CloseOnEscape

    onAboutToShow: {
        resultText = ""
        chosen = { settings: true, folders: true, library: true, covers: true }
        controller.refreshSizes()
    }

    function sizeOf(key) {
        const bytes = controller.sizes[key]
        return bytes === undefined ? "…" : bytes > 0 ? Theme.formatBytes(bytes) : qsTr("empty")
    }

    Connections {
        target: root.controller
        function onBackupFinished(ok, message) { root.resultOk = ok; root.resultText = message }
    }

    ColumnLayout {
        width: parent.width
        spacing: Theme.sp4

        Text {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("Saves the chosen parts into one ZIP file. Restore it later on this or another computer.")
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.titleMd
            color: Theme.fgSurfaceVariant
        }

        Repeater {
            model: root.parts
            delegate: RowLayout {
                required property var modelData
                Layout.fillWidth: true
                spacing: Theme.sp3
                enabled: !root.controller.busy
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    ThemedSwitch {
                        Layout.fillWidth: true
                        text: modelData.label
                        checked: root.chosen[modelData.key] === true
                        onToggled: {
                            const copy = Object.assign({}, root.chosen)
                            copy[modelData.key] = checked
                            root.chosen = copy
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        Layout.leftMargin: Theme.fs(46)
                        wrapMode: Text.WordWrap
                        text: modelData.hint
                        font.family: Theme.fontFamilyBody
                        font.pixelSize: Theme.labelLg
                        color: Theme.outline
                    }
                }
                Text {
                    Layout.alignment: Qt.AlignTop
                    text: root.sizeOf(modelData.key)
                    font.family: Theme.fontFamilyMono
                    font.pixelSize: Theme.monoLg
                    color: Theme.fgSurfaceVariant
                }
            }
        }

        ProgressTrack {
            visible: root.controller.busy
            Layout.fillWidth: true
            value: root.controller.progress
        }
        Text {
            visible: root.resultText.length > 0
            Layout.fillWidth: true
            wrapMode: Text.WrapAnywhere
            text: root.resultText
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.labelXl
            color: root.resultOk ? Theme.online : Theme.error
        }

        RowLayout {
            Layout.alignment: Qt.AlignRight
            spacing: Theme.sp2
            ThemedButton {
                text: root.controller.busy ? qsTr("Cancel") : qsTr("Close")
                variant: "ghost"
                onClicked: root.controller.busy ? root.controller.cancel() : root.close()
            }
            ThemedButton {
                text: qsTr("Back up…")
                variant: "primary"
                iconName: "backup"
                enabled: !root.controller.busy && root.chosenKeys.length > 0
                onClicked: {
                    saveDialog.selectedFile = saveDialog.currentFolder + "/" + root.controller.suggestedFileName()
                    saveDialog.open()
                }
            }
        }
    }

    FileDialog {
        id: saveDialog
        title: qsTr("Save backup as")
        fileMode: FileDialog.SaveFile
        nameFilters: [qsTr("MatryoshkaV2 backup (*.zip)")]
        defaultSuffix: "zip"
        currentFolder: StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
        onAccepted: {
            root.resultText = ""
            root.controller.backup(root.chosenKeys, selectedFile)
        }
    }
}
