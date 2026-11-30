import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Settings > Audio & Video: how the mpv players (integrated and external)
// output sound and picture. Stored in the "player" section of config.json;
// PlayerProfile::avOptions turns it into mpv options. MPC-HC has its own
// settings (LAV Filters), so the page only explains that for it.
Flickable {
    id: page

    property AppConfig appConfig
    property PlayerController player

    readonly property string kind: value("kind") || ""
    readonly property bool isMpc: kind !== "mpv" && kind !== "mpv-embedded"
    readonly property bool passthrough: value("audioOutput") === "passthrough"
    readonly property var codecs: [
        { id: "ac3", label: qsTr("Dolby Digital") },
        { id: "eac3", label: qsTr("Dolby Digital Plus") },
        { id: "dts", label: qsTr("DTS") },
        { id: "dts-hd", label: qsTr("DTS-HD MA / DTS:X") },
        { id: "truehd", label: qsTr("Dolby TrueHD / Atmos") },
    ]

    // `revision >= 0` creates the binding dependency (see PlayerSettingsPage).
    function value(key) {
        return appConfig.revision >= 0 ? appConfig.sectionValue("player", key) : undefined
    }
    function set(key, v) { appConfig.setSectionValue("player", key, v) }

    function codecList() { return (value("audioPassthrough") || "").split(",").filter(c => c.length > 0) }
    function toggleCodec(id, on) {
        const current = codecList()
        // Kept in the order of `codecs`, so config.json stays tidy.
        const next = codecs.map(c => c.id).filter(c => c === id ? on : current.indexOf(c) >= 0)
        set("audioPassthrough", next.join(","))
    }

    // Devices are looked up when the page is shown: a receiver switched on
    // later appears without restarting MatryoshkaV2.
    onVisibleChanged: if (visible && !isMpc) player.refreshAudioDevices()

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

        Hint {
            visible: page.isMpc
            text: qsTr("These settings are for the two mpv players. MPC-HC uses its own audio and video settings: for untouched audio to the receiver, turn on bitstreaming in MPC-HC › Options › Internal Filters › Audio Decoder (LAV Audio).")
        }

        ColumnLayout {
            visible: !page.isMpc
            Layout.fillWidth: true
            spacing: Theme.sp3

            SectionLabel { text: qsTr("Audio output") }
            ThemedRadio {
                text: qsTr("Passthrough to the receiver (untouched)")
                checked: page.passthrough
                onToggled: if (checked) page.set("audioOutput", "passthrough")
            }
            Flow {
                visible: page.passthrough
                Layout.fillWidth: true
                Layout.leftMargin: Theme.sp6
                spacing: Theme.sp2
                Repeater {
                    model: page.codecs
                    FilterChip {
                        required property var modelData
                        text: modelData.label
                        checked: page.codecList().indexOf(modelData.id) >= 0
                        onClicked: {
                            page.toggleCodec(modelData.id, checked)
                            checked = Qt.binding(() => page.codecList().indexOf(modelData.id) >= 0)
                        }
                    }
                }
            }
            Hint {
                visible: page.passthrough
                Layout.leftMargin: Theme.sp6
                text: qsTr("The receiver decodes these formats itself and shows e.g. \"DTS\" instead of \"PCM\". Formats switched off, and all others (AAC, FLAC, …), are decoded by mpv. Dolby Digital Plus, TrueHD and DTS-HD need HDMI; over optical/coax S/PDIF keep only Dolby Digital and DTS. The volume is then set on the receiver.")
            }
            ThemedRadio {
                text: qsTr("Decode in MatryoshkaV2 (PCM)")
                checked: !page.passthrough
                onToggled: if (checked) page.set("audioOutput", "decode")
            }

            OptionSwitch {
                visible: Qt.platform.os === "windows"
                Layout.topMargin: Theme.sp2
                key: "audioExclusive"
                text: qsTr("Exclusive mode (bypass the Windows mixer)")
            }
            Hint {
                visible: Qt.platform.os === "windows"
                text: qsTr("Sends the sound bit for bit, without resampling to 48 kHz. Needed for TrueHD and DTS-HD. While a movie plays, other programs cannot play sound on that device.")
            }

            SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Audio device") }
            Flow {
                Layout.fillWidth: true
                spacing: Theme.sp2
                Choice { key: "audioDevice"; choice: "auto"; text: qsTr("System default") }
                Repeater {
                    model: page.player.audioDevices
                    Choice {
                        required property var modelData
                        key: "audioDevice"
                        choice: modelData.name
                        text: modelData.description || modelData.name
                    }
                }
                // The chosen device is missing (switched off, unplugged):
                // still shown, so the choice is not silently lost.
                Choice {
                    readonly property string current: page.value("audioDevice") || "auto"
                    visible: current !== "auto" && !page.player.audioDevices.some(d => d.name === current)
                    key: "audioDevice"
                    choice: current
                    text: qsTr("%1 (not found)").arg(current)
                }
            }
            Hint {
                text: page.player.libmpvVersion().length > 0
                      ? qsTr("For passthrough over HDMI choose the output of the graphics card the receiver is connected to.")
                      : qsTr("libmpv was not found, so the devices cannot be listed. The external mpv uses the system default.")
            }

            SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Speakers (decoded audio)") }
            Flow {
                Layout.fillWidth: true
                spacing: Theme.sp2
                Choice { key: "audioChannels"; choice: "auto"; text: qsTr("As the device reports") }
                Choice { key: "audioChannels"; choice: "7.1"; text: "7.1" }
                Choice { key: "audioChannels"; choice: "5.1"; text: "5.1" }
                Choice { key: "audioChannels"; choice: "stereo"; text: qsTr("Stereo") }
            }
            Hint { text: qsTr("Used when mpv decodes. Fewer channels than the movie has are mixed down.") }

            SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Audio delay") }
            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.sp3
                ThemedSlider {
                    Layout.fillWidth: true
                    from: -500; to: 500; stepSize: 10
                    snapMode: Slider.SnapAlways
                    value: page.value("audioDelayMs") || 0
                    onMoved: page.set("audioDelayMs", Math.round(value))
                }
                Text {
                    Layout.preferredWidth: Theme.fs(72)
                    horizontalAlignment: Text.AlignRight
                    text: (page.value("audioDelayMs") || 0) + " ms"
                    font.family: Theme.fontFamilyMono
                    font.pixelSize: Theme.monoLg
                    color: Theme.primary
                }
                ThemedButton {
                    text: qsTr("Reset")
                    variant: "ghost"
                    enabled: (page.value("audioDelayMs") || 0) !== 0
                    onClicked: page.set("audioDelayMs", 0)
                }
            }
            Hint { text: qsTr("Positive values play the sound later, e.g. when the TV shows the picture late.") }

            SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Hardware decoding") }
            Flow {
                Layout.fillWidth: true
                spacing: Theme.sp2
                Choice { key: "hwdec"; choice: "auto-safe"; text: qsTr("Auto (recommended)") }
                Choice { key: "hwdec"; choice: "auto-copy"; text: qsTr("Auto, copy back") }
                Choice { key: "hwdec"; choice: "no"; text: qsTr("Off") }
            }
            Hint { text: qsTr("The graphics card decodes the video, which keeps 4K HEVC smooth. \"Copy back\" or \"Off\" helps if the picture shows errors.") }

            SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Picture") }
            Flow {
                Layout.fillWidth: true
                spacing: Theme.sp2
                Choice { key: "videoQuality"; choice: "standard"; text: qsTr("Standard scaling") }
                Choice { key: "videoQuality"; choice: "high"; text: qsTr("High-quality scaling") }
            }
            Hint { text: qsTr("High quality sharpens upscaled DVDs and HD movies on a 4K screen. It needs a stronger graphics card.") }
            OptionSwitch { key: "deband"; text: qsTr("Deband (smooths colour steps in skies and dark scenes)") }
            OptionSwitch { key: "deinterlace"; text: qsTr("Deinterlace (old TV recordings and DVDs with combing)") }

            Hint {
                Layout.topMargin: Theme.sp4
                text: qsTr("Changes apply to the next movie. Extra arguments in Settings › Player override these settings.")
            }
        }
    }
}
