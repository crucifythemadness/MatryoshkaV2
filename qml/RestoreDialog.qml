import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

// Restore: choose a backup ZIP, see what it contains, pick the parts. The
// chosen parts replace the current ones; they are unpacked first and put in
// place when MatryoshkaV2 restarts (BackupRestoreController).
ThemedPopup {
    id: root

    property BackupRestoreController controller
    property url file
    property var info: ({})
    property var chosen: ({})
    property string errorText

    readonly property var labels: ({
        settings: qsTr("Settings"),
        folders: qsTr("Scan folders and drives"),
        library: qsTr("Library"),
        covers: qsTr("Covers and TMDB data")
    })
    readonly property var available: info.valid ? info.categories : []
    readonly property var chosenKeys: available.filter(k => chosen[k])

    title: qsTr("Restore a backup")
    width: Math.min(Theme.fs(560), parent ? parent.width - 2 * Theme.sp8 : Theme.fs(560))
    closePolicy: controller && controller.busy ? Popup.NoAutoClose : Popup.CloseOnEscape

    onAboutToShow: { file = ""; info = {}; chosen = {}; errorText = "" }

    Connections {
        target: root.controller
        function onInspected(info) {
            root.info = info
            root.errorText = info.valid ? "" : info.error
            const all = {}
            for (const key of (info.categories || []))
                all[key] = true
            root.chosen = all
        }
        function onRestoreStaged(ok, message) {
            if (ok)
                root.controller.restartToFinishRestore()
            else
                root.errorText = message
        }
    }

    component Hint: Text {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        font.family: Theme.fontFamilyBody
        font.pixelSize: Theme.titleMd
        color: Theme.fgSurfaceVariant
    }

    ColumnLayout {
        width: parent.width
        spacing: Theme.sp4

        Hint { text: qsTr("Choose a backup file made with MatryoshkaV2.") }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp3
            Text {
                Layout.fillWidth: true
                text: root.file.toString() ? root.controller.displayPath(root.file) : qsTr("No file chosen")
                elide: Text.ElideMiddle
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.monoLg
                color: root.file.toString() ? Theme.fgSurface : Theme.outline
            }
            ThemedButton {
                text: qsTr("Choose…")
                enabled: !root.controller.busy
                onClicked: openDialog.open()
            }
        }

        Text {
            visible: root.info.valid === true
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("Made on %1 with version %2.")
                    .arg(root.info.created ? root.info.created.toLocaleString(Qt.locale(), Locale.ShortFormat) : "?")
                    .arg(root.info.version || "?")
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.labelXl
            color: Theme.fgSurfaceVariant
        }

        Repeater {
            model: root.available
            delegate: ThemedSwitch {
                required property string modelData
                Layout.fillWidth: true
                enabled: !root.controller.busy
                text: modelData === "covers"
                      ? qsTr("%1 (%n file(s))", "", root.info.coverFiles).arg(root.labels[modelData])
                      : root.labels[modelData]
                checked: root.chosen[modelData] === true
                onToggled: {
                    const copy = Object.assign({}, root.chosen)
                    copy[modelData] = checked
                    root.chosen = copy
                }
            }
        }

        Text {
            visible: root.chosenKeys.length > 0
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("The chosen parts replace your current ones. MatryoshkaV2 restarts to finish the restore.")
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.labelXl
            color: Theme.tertiary
        }
        ProgressTrack {
            visible: root.controller.busy
            Layout.fillWidth: true
            value: root.controller.progress
        }
        Text {
            visible: root.errorText.length > 0
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: root.errorText
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.labelXl
            color: Theme.error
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
                text: qsTr("Restore and restart")
                variant: "primary"
                enabled: !root.controller.busy && root.chosenKeys.length > 0
                onClicked: confirm.open()
            }
        }
    }

    FileDialog {
        id: openDialog
        title: qsTr("Choose a backup")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("MatryoshkaV2 backup (*.zip)")]
        currentFolder: StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
        onAccepted: {
            root.file = selectedFile
            root.info = {}
            root.errorText = ""
            root.controller.inspect(selectedFile)
        }
    }

    ConfirmDialog {
        id: confirm
        title: qsTr("Restore backup")
        message: qsTr("Replace these parts with the backup?\n\n%1\n\nMatryoshkaV2 closes and starts again.")
                     .arg(root.chosenKeys.map(k => "• " + root.labels[k]).join("\n"))
        confirmText: qsTr("Restore and restart")
        onConfirmed: {
            root.errorText = ""
            root.controller.restore(root.file, root.chosenKeys)
        }
    }
}
