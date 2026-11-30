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

    // Format groups shown as chips; one chip switches all extensions of its
    // container. The defaults (first five) match defaultScanExtensions() in C++.
    readonly property var formats: [
        { label: "MKV", exts: ["mkv"] },
        { label: "MP4", exts: ["mp4", "m4v"] },
        { label: qsTr("Blu-ray (M2TS)"), exts: ["m2ts", "mts"] },
        { label: qsTr("TS recordings"), exts: ["ts"] },
        { label: "WebM", exts: ["webm"] },
        { label: "AVI", exts: ["avi"] },
        { label: "MOV", exts: ["mov"] }
    ]
    readonly property var defaultExtensions: ["mkv", "mp4", "m4v", "m2ts", "mts", "ts", "webm"]

    function extensions() {
        const list = page.value("scan", "extensions")
        return list && list.length > 0 ? list : defaultExtensions
    }
    function formatOn(exts) {
        const list = extensions()
        return exts.some(e => list.indexOf(e) >= 0)
    }
    function chipExtensions() {
        return formats.reduce((all, f) => all.concat(f.exts), [])
    }
    function extraExtensions() {
        const known = chipExtensions()
        return extensions().filter(e => known.indexOf(e) < 0)
    }
    function saveExtensions(list) {
        // An empty list would find nothing; the C++ side would fall back to
        // the defaults anyway, so keep the current list instead.
        if (list.length > 0)
            appConfig.setSectionValue("scan", "extensions", list)
    }
    function toggleFormat(exts, on) {
        const rest = extensions().filter(e => exts.indexOf(e) < 0)
        saveExtensions(on ? rest.concat(exts) : rest)
    }
    function setExtraExtensions(text) {
        const extra = text.split(/[ ,;]+/).map(s => s.replace(/^\./, "").toLowerCase()).filter(s => s.length > 0)
        const known = chipExtensions()
        const chips = extensions().filter(e => known.indexOf(e) >= 0)
        saveExtensions(chips.concat(extra.filter(e => chips.indexOf(e) < 0 && known.indexOf(e) < 0)))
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

        // Both radio groups share this column; without explicit groups Qt makes
        // all five mutually exclusive, so one group always showed nothing.
        ButtonGroup { id: autoScanGroup }
        ButtonGroup { id: parseSpeedGroup }

        SectionLabel { text: qsTr("Automatic scan") }
        ThemedRadio {
            ButtonGroup.group: autoScanGroup
            text: qsTr("Manual – only when I press \"Scan all\" or rescan a folder")
            checked: page.value("scan", "autoScan") !== "startupAndOnline"
            onToggled: if (checked) page.appConfig.setSectionValue("scan", "autoScan", "manual")
        }
        ThemedRadio {
            ButtonGroup.group: autoScanGroup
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
        Flow {
            Layout.fillWidth: true
            spacing: Theme.sp2
            Repeater {
                model: page.formats
                FilterChip {
                    required property var modelData
                    text: modelData.label
                    checked: page.formatOn(modelData.exts)
                    onClicked: {
                        page.toggleFormat(modelData.exts, checked)
                        checked = Qt.binding(() => page.formatOn(modelData.exts))
                    }
                }
            }
        }
        RowLayout {
            spacing: Theme.sp3
            Text {
                text: qsTr("More extensions")
                font.family: Theme.fontFamilyBody
                font.pixelSize: Theme.labelXl
                color: Theme.fgSurface
            }
            ThemedTextField {
                Layout.preferredWidth: Theme.fs(200)
                placeholderText: qsTr("e.g. mpg, wmv")
                text: page.extraExtensions().join(", ")
                onEditingFinished: page.setExtraExtensions(text)
            }
        }
        Hint { text: qsTr("Blu-ray and DVD folders (BDMV, VIDEO_TS) are skipped: they hold menus and extras, not single movies. Changes apply at the next scan.") }

        SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("MediaInfo analysis") }
        ThemedRadio {
            ButtonGroup.group: parseSpeedGroup
            text: qsTr("Fast – container headers only")
            checked: page.value("mediainfo", "parseSpeed") === "fast"
            onToggled: if (checked) page.appConfig.setSectionValue("mediainfo", "parseSpeed", "fast")
        }
        ThemedRadio {
            ButtonGroup.group: parseSpeedGroup
            text: qsTr("Normal (recommended)")
            checked: page.value("mediainfo", "parseSpeed") === "normal"
            onToggled: if (checked) page.appConfig.setSectionValue("mediainfo", "parseSpeed", "normal")
        }
        ThemedRadio {
            ButtonGroup.group: parseSpeedGroup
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
