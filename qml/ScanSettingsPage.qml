import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

// Settings > Scan & MediaInfo. Values live in config.json sections "scan" and
// "mediainfo" (defaults in AppConfig::defaultSection) and are saved at once.
Flickable {
    id: page

    property AppConfig appConfig

    // `revision >= 0` creates the binding dependency, so every binding that
    // calls value() is re-evaluated after a change.
    function value(section, key) {
        return appConfig.revision >= 0 ? appConfig.sectionValue(section, key) : undefined
    }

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

        SectionLabel { text: qsTr("Automatic scan") }
        ThemedRadio {
            text: qsTr("Manual – only when I press \"Scan all\" or rescan a folder")
            checked: page.value("scan", "autoScan") !== "startupAndOnline"
            onToggled: if (checked) page.appConfig.setSectionValue("scan", "autoScan", "manual")
        }
        ThemedRadio {
            text: qsTr("At startup and whenever a drive comes online")
            checked: page.value("scan", "autoScan") === "startupAndOnline"
            onToggled: if (checked) page.appConfig.setSectionValue("scan", "autoScan", "startupAndOnline")
        }
        Hint { text: qsTr("Automatic scans are incremental: unchanged files are skipped, so they are quick.") }

        SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Performance") }
        SliderRow { label: qsTr("Parallel reads (local drives)"); key: "threads" }
        SliderRow { label: qsTr("Parallel reads (network shares)"); key: "networkThreads" }

        SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Drives") }
        SliderRow { label: qsTr("Check drives every"); key: "pollSeconds"; from: 2; to: 30; unit: " s" }
        Hint { text: qsTr("How quickly a drive or network share that goes offline or comes back is noticed. A network share whose machine stops answering is shown offline within about 2 seconds of the next check.") }

        SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("File types") }
        ThemedTextField {
            Layout.preferredWidth: Theme.fs(260)
            text: (page.value("scan", "extensions") || ["mkv"]).join(", ")
            onEditingFinished: {
                const list = text.split(/[ ,;]+/).map(s => s.replace(/^\./, "").toLowerCase()).filter(s => s.length > 0)
                page.appConfig.setSectionValue("scan", "extensions", list.length > 0 ? list : ["mkv"])
            }
        }
        Hint { text: qsTr("Comma-separated file extensions. Version 1 is tuned for MKV.") }

        SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("MediaInfo analysis") }
        ThemedRadio {
            text: qsTr("Fast – container headers only")
            checked: page.value("mediainfo", "parseSpeed") === "fast"
            onToggled: if (checked) page.appConfig.setSectionValue("mediainfo", "parseSpeed", "fast")
        }
        ThemedRadio {
            text: qsTr("Normal (recommended)")
            checked: page.value("mediainfo", "parseSpeed") === "normal"
            onToggled: if (checked) page.appConfig.setSectionValue("mediainfo", "parseSpeed", "normal")
        }
        ThemedRadio {
            text: qsTr("Thorough – most accurate bitrates, slowest")
            checked: page.value("mediainfo", "parseSpeed") === "thorough"
            onToggled: if (checked) page.appConfig.setSectionValue("mediainfo", "parseSpeed", "thorough")
        }
        ThemedSwitch {
            text: qsTr("Read audio and subtitle track titles")
            checked: page.value("mediainfo", "readTrackTitles") === true
            onToggled: page.appConfig.setSectionValue("mediainfo", "readTrackTitles", checked)
        }
        Hint { text: qsTr("Changes apply to files read from now on. Unchanged files keep their data until they change.") }

        SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("MediaInfo library") }
        RowLayout {
            spacing: Theme.sp2
            StatusDot { online: MediaInfoStatus.available }
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WrapAnywhere
                text: MediaInfoStatus.available
                      ? MediaInfoStatus.version + "\n" + MediaInfoStatus.loadedFrom
                      : qsTr("MediaInfo was not found. Choose MediaInfo.dll / libmediainfo.so below.")
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.monoSm
                color: MediaInfoStatus.available ? Theme.fgSurfaceVariant : Theme.offline
            }
        }
        RowLayout {
            spacing: Theme.sp2
            ThemedButton {
                text: qsTr("Choose library…")
                onClicked: libraryDialog.open()
            }
            Text {
                Layout.fillWidth: true
                text: page.value("mediainfo", "libraryPath") || qsTr("(automatic)")
                elide: Text.ElideMiddle
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.monoSm
                color: Theme.outline
            }
        }
    }

    component SliderRow: RowLayout {
        id: sliderRow
        property string label
        property string key
        property int from: 1
        property int to: 4
        property string unit
        Layout.fillWidth: true
        spacing: Theme.sp3
        Text {
            Layout.preferredWidth: Theme.fs(230)
            text: sliderRow.label
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.labelXl
            color: Theme.fgSurface
        }
        ThemedSlider {
            Layout.fillWidth: true
            from: sliderRow.from; to: sliderRow.to; stepSize: 1
            snapMode: Slider.SnapAlways
            value: page.value("scan", sliderRow.key)
            onMoved: page.appConfig.setSectionValue("scan", sliderRow.key, Math.round(value))
        }
        Text {
            Layout.preferredWidth: Theme.fs(44)
            text: page.value("scan", sliderRow.key) + sliderRow.unit
            font.family: Theme.fontFamilyMono
            font.pixelSize: Theme.monoLg
            color: Theme.primary
        }
    }

    FileDialog {
        id: libraryDialog
        title: qsTr("Choose the MediaInfo library")
        nameFilters: Qt.platform.os === "windows" ? ["MediaInfo (MediaInfo.dll)", "DLL (*.dll)"]
                                                  : ["MediaInfo (libmediainfo.so*)"]
        onAccepted: {
            const path = MediaInfoStatus.localPath(selectedFile)
            page.appConfig.setSectionValue("mediainfo", "libraryPath", path)
            MediaInfoStatus.load(path)
        }
    }
}
