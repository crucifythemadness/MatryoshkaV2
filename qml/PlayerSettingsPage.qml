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
    property string screenName

    readonly property bool isMpc: value("kind") !== "mpv"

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
            checked: !page.isMpc
            onToggled: if (checked) page.set("kind", "mpv")
        }
        RowLayout {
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
        OptionSwitch { key: "minimizeWhilePlaying"; text: qsTr("Minimize MatryoshkaV2 as soon as the player window appears (restored when the player closes)") }

        SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Monitor") }
        Flow {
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
            placeholderText: page.isMpc ? qsTr("e.g. /shaderpreset \"Sharpen\"") : qsTr("e.g. --hwdec=auto")
            text: page.value("extraArguments") || ""
            onEditingFinished: page.set("extraArguments", text)
        }

        SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Command line preview") }
        Rectangle {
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
