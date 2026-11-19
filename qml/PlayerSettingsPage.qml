import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

// Settings > Player: which player, where it is, and the command line switches
// used when MatryoshkaV2 starts a movie (config.json section "player").
Flickable {
    id: page

    property AppConfig appConfig
    property PlayerController player
    property BackupRestoreController backup
    property string screenName

    readonly property string kind: value("kind") || ""
    readonly property bool isEmbedded: kind === "mpv-embedded"
    readonly property bool isMpc: !isEmbedded && kind !== "mpv"
    readonly property bool isExternal: !isEmbedded

    // `revision >= 0` creates the binding dependency, so every binding that
    // calls value() is re-evaluated after a change.
    function value(key) {
        return appConfig.revision >= 0 ? appConfig.sectionValue("player", key) : undefined
    }
    function set(key, v) { appConfig.setSectionValue("player", key, v) }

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
    component OptionSwitch: ThemedSwitch {
        property string key
        Layout.fillWidth: true
        checked: page.value(key) === true
        onToggled: page.set(key, checked)
    }
    component Choice: FilterChip {
        property string key
        property var choice
        checked: page.value(key) === choice
        onClicked: { page.set(key, choice); checked = Qt.binding(() => page.value(key) === choice) }
    }

    ColumnLayout {
        id: column
        width: page.width - Theme.sp3
        spacing: Theme.sp3

        SectionLabel { text: qsTr("Player") }
        ThemedRadio {
            text: qsTr("MPC-HC (Windows)")
            checked: page.isMpc
            onToggled: if (checked) page.set("kind", "mpc-hc")
        }
        ThemedRadio {
            text: qsTr("mpv (Linux, also available for Windows)")
            checked: page.kind === "mpv"
            onToggled: if (checked) page.set("kind", "mpv")
        }
        ThemedRadio {
            text: qsTr("mpv integrated (plays inside MatryoshkaV2)")
            checked: page.isEmbedded
            onToggled: if (checked) page.set("kind", "mpv-embedded")
        }

        // Integrated player: libmpv status and the restart it needs.
        RowLayout {
            visible: page.isEmbedded
            Layout.fillWidth: true
            spacing: Theme.sp2
            StatusDot { online: page.player.libmpvVersion().length > 0 }
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: page.player.libmpvVersion().length > 0
                      ? qsTr("libmpv (%1) is ready.").arg(page.player.libmpvVersion())
                      : qsTr("libmpv was not found. Reinstall MatryoshkaV2 to get it back.")
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.monoSm
                color: Theme.fgSurfaceVariant
            }
        }
        // The scene graph's graphics API is chosen at start-up (main.cpp), so
        // switching to or away from the integrated player needs a restart.
        Rectangle {
            readonly property bool needed: page.appConfig.revision >= 0 && page.isEmbedded !== page.player.embeddedReady()
            visible: needed
            Layout.fillWidth: true
            implicitHeight: restartRow.implicitHeight + 2 * Theme.sp3
            radius: Theme.radiusMd
            color: Theme.p10
            RowLayout {
                id: restartRow
                anchors.fill: parent
                anchors.margins: Theme.sp3
                spacing: Theme.sp3
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: page.isEmbedded
                          ? qsTr("The integrated player takes effect after a restart of MatryoshkaV2.")
                          : qsTr("Restart MatryoshkaV2 to finish switching away from the integrated player.")
                    font.family: Theme.fontFamilyBody
                    font.pixelSize: Theme.labelXl
                    color: Theme.fgSurface
                }
                ThemedButton {
                    text: qsTr("Restart now")
                    variant: "primary"
                    onClicked: page.backup.restart()
                }
            }
        }

        RowLayout {
            visible: page.isExternal
            Layout.fillWidth: true
            spacing: Theme.sp2
            StatusDot { online: page.appConfig.revision >= 0 && page.player.detectedExecutable().length > 0 }
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WrapAnywhere
                text: {
                    const exe = page.appConfig.revision >= 0 ? page.player.detectedExecutable() : ""
                    return exe.length > 0 ? exe : qsTr("%1 was not found – choose its executable.").arg(page.player.playerName())
                }
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.monoSm
                color: Theme.fgSurfaceVariant
            }
            ThemedButton { text: qsTr("Browse…"); onClicked: exeDialog.open() }
            ThemedButton {
                text: qsTr("Auto")
                variant: "ghost"
                visible: (page.value("executable") || "").length > 0
                onClicked: page.set("executable", "")
            }
        }

        SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("When a movie starts") }
        OptionSwitch { key: "fullscreen"; text: qsTr("Full screen") }
        OptionSwitch { key: "play"; text: qsTr("Start playing immediately"); visible: page.isMpc }
        OptionSwitch { key: "closeAfterPlayback"; text: qsTr("Close the player when the movie ends") }
        OptionSwitch { key: "mute"; text: qsTr("Start muted") }
        OptionSwitch { key: "newInstance"; text: qsTr("Always open a new player window"); visible: page.isMpc }
        OptionSwitch { key: "noFocus"; text: qsTr("Open in the background (no focus)"); visible: page.isMpc }
        OptionSwitch { key: "minimizeWhilePlaying"; visible: page.isExternal; text: qsTr("Minimize MatryoshkaV2 as soon as the player window appears (restored when the player closes)") }
        Hint {
            visible: !page.isMpc
            text: page.isEmbedded
                  ? qsTr("Full screen covers the whole display, taskbar included, while the movie plays. A movie stopped partway asks \"Resume / Start over\" the next time.")
                  : qsTr("mpv tells MatryoshkaV2 where you stopped, so the next Play asks \"Resume / Start over\". MPC-HC can remember positions itself (in its Options).")
        }

        SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Monitor"); visible: page.isExternal }
        Flow {
            visible: page.isExternal
            Layout.fillWidth: true
            spacing: Theme.sp2
            Choice { key: "monitor"; choice: 0; text: qsTr("Same as MatryoshkaV2") }
            Repeater {
                model: Qt.application.screens.length
                Choice { required property int index; key: "monitor"; choice: index + 1; text: qsTr("Monitor %1").arg(index + 1) }
            }
        }

        SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Volume") }
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp3
            ThemedSwitch {
                text: qsTr("Set volume")
                checked: page.value("volume") >= 0
                onToggled: page.set("volume", checked ? 80 : -1)
            }
            ThemedSlider {
                Layout.fillWidth: true
                enabled: page.value("volume") >= 0
                from: 0; to: 100; stepSize: 5
                value: Math.max(0, page.value("volume"))
                onMoved: page.set("volume", Math.round(value))
            }
            Text {
                Layout.preferredWidth: Theme.fs(44)
                text: page.value("volume") >= 0 ? page.value("volume") + " %" : qsTr("player")
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.monoLg
                color: Theme.primary
            }
        }

        SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Window layout (MPC-HC view preset)"); visible: page.isMpc }
        Flow {
            visible: page.isMpc
            Layout.fillWidth: true
            spacing: Theme.sp2
            Choice { key: "viewPreset"; choice: 0; text: qsTr("Unchanged") }
            Choice { key: "viewPreset"; choice: 1; text: qsTr("Minimal") }
            Choice { key: "viewPreset"; choice: 2; text: qsTr("Compact") }
            Choice { key: "viewPreset"; choice: 3; text: qsTr("Normal") }
        }

        SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Preferred languages (mpv)"); visible: !page.isMpc }
        RowLayout {
            visible: !page.isMpc
            spacing: Theme.sp3
            ThemedTextField {
                Layout.preferredWidth: Theme.fs(180)
                placeholderText: qsTr("Audio, e.g. de,en")
                text: page.value("audioLanguage") || ""
                onEditingFinished: page.set("audioLanguage", text.trim())
            }
            ThemedTextField {
                Layout.preferredWidth: Theme.fs(180)
                placeholderText: qsTr("Subtitles, e.g. de")
                text: page.value("subtitleLanguage") || ""
                onEditingFinished: page.set("subtitleLanguage", text.trim())
            }
        }
        Hint {
            visible: page.isMpc
            text: qsTr("MPC-HC chooses audio and subtitle languages from its own settings (Options › Playback › Default track preference).")
        }

        SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Extra arguments") }
        ThemedTextField {
            Layout.fillWidth: true
            placeholderText: page.isMpc ? qsTr("e.g. /shaderpreset \"Sharpen\"")
                           : page.isEmbedded ? qsTr("e.g. --hwdec=d3d11va --deband") : qsTr("e.g. --hwdec=auto")
            text: page.value("extraArguments") || ""
            onEditingFinished: page.set("extraArguments", text)
        }
        Hint {
            readonly property var ignored: page.appConfig.revision >= 0 && page.isEmbedded ? page.player.ignoredEmbeddedArguments() : []
            visible: page.isEmbedded
            text: ignored.length > 0
                  ? qsTr("Ignored (not an mpv option): %1").arg(ignored.join(" "))
                  : qsTr("mpv options as --name=value, --flag or --no-flag. They are applied when the next movie starts.")
            color: ignored.length > 0 ? Theme.error : Theme.outline
        }

        SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Command line preview"); visible: page.isExternal }
        Rectangle {
            visible: page.isExternal
            Layout.fillWidth: true
            implicitHeight: preview.implicitHeight + 2 * Theme.sp3
            radius: Theme.radiusMd
            color: Theme.surfaceContainerLowest
            Text {
                id: preview
                anchors.fill: parent
                anchors.margins: Theme.sp3
                wrapMode: Text.WrapAnywhere
                text: page.appConfig.revision >= 0 ? page.player.commandPreview(page.screenName) : ""
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.monoMd
                color: Theme.secondary
            }
        }
    }

    FileDialog {
        id: exeDialog
        title: qsTr("Choose the player executable")
        nameFilters: Qt.platform.os === "windows" ? [qsTr("Programs (*.exe)")] : [qsTr("All files (*)")]
        onAccepted: page.set("executable", page.player.localPath(selectedFile))
    }
}
