import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Search field, filter chips, result count, view mode and "Scan all".
Rectangle {
    id: root

    property LibraryFilterProxy proxy
    property LibraryModel library
    property ScanController scanner
    property AppConfig appConfig
    property alias searchField: searchField
    property alias scanButton: scanButton

    // The keys go back to the library list (see "Scan all").
    signal leaveRequested()

    function toggle(list, value, on) {
        const copy = list.filter(v => v !== value)
        if (on) copy.push(value)
        return copy
    }

    implicitHeight: content.implicitHeight + 2 * Theme.sp3
    color: Theme.surfaceContainerLow

    // View modes: table, poster grid and card list. Series are always a table.
    component ViewModeButton: IconButton {
        property string mode
        property string label
        property string disabledHint: qsTr("coming later")
        readonly property bool active: root.appConfig.revision >= 0 && !root.seriesMode
                                       && root.appConfig.sectionValue("library", "viewMode") === mode
        buttonSize: Theme.fs(30)
        iconColor: active || (root.seriesMode && mode === "table") ? Theme.primary : Theme.fgSurfaceVariant
        tooltip: enabled ? label : label + " – " + disabledHint
        onClicked: root.appConfig.setSectionValue("library", "viewMode", mode)
    }

    readonly property bool seriesMode: proxy.mediaType === "episode"
    // Count of the current kind; the filter text shows "x of y" within it.
    readonly property int kindCount: seriesMode ? library.episodeCount : library.movieCount

    ColumnLayout {
        id: content
        anchors.fill: parent
        anchors.margins: Theme.sp3
        anchors.leftMargin: Theme.sp4
        anchors.rightMargin: Theme.sp4
        spacing: Theme.sp2

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp3

            SegmentedControl {
                segmentHeight: Theme.controlHeight - 4
                value: root.proxy.mediaType
                model: [{ label: qsTr("Movies"), value: "movie" }, { label: qsTr("Series"), value: "episode" }]
                onActivated: (kind) => {
                    root.proxy.mediaType = kind
                    root.appConfig.setSectionValue("library", "mediaType", kind)
                }
            }

            ThemedTextField {
                id: searchField
                Layout.fillWidth: true
                Layout.maximumWidth: Theme.fs(560)
                leftPadding: Theme.sp3 + Theme.iconSize + Theme.sp2
                placeholderText: qsTr("Search title, year, drive…  e.g.  4k  hevc  audio:de  sub:en  dup")
                onTextChanged: searchDelay.restart()
                Keys.onEscapePressed: text = ""

                SvgIcon {
                    anchors.left: parent.left
                    anchors.leftMargin: Theme.sp3
                    anchors.verticalCenter: parent.verticalCenter
                    name: "search"
                    color: Theme.outline
                }
                Timer {
                    id: searchDelay
                    interval: 150
                    onTriggered: root.proxy.query = searchField.text
                }
            }

            Text {
                text: root.proxy.count !== root.kindCount
                      ? qsTr("%1 of %2").arg(root.proxy.count).arg(root.kindCount)
                      : root.seriesMode ? qsTr("%n episode(s)", "", root.kindCount)
                                        : qsTr("%n movie(s)", "", root.kindCount)
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.monoMd
                color: Theme.fgSurfaceVariant
            }

            Item { Layout.fillWidth: true }

            Row {
                spacing: 2
                ViewModeButton { mode: "table"; label: qsTr("Table"); iconName: "library" }
                ViewModeButton {
                    mode: "grid"; label: qsTr("Poster grid"); iconName: "mediacenter"
                    enabled: !root.seriesMode
                    disabledHint: qsTr("series are shown as a table; posters are in Media Center")
                }
                ViewModeButton {
                    mode: "cards"; label: qsTr("Card list"); iconName: "cards"
                    enabled: !root.seriesMode
                    disabledHint: qsTr("series are shown as a table")
                }
            }

            // Reached with Tab from the list (remote: Yellow); a click or Qt's
            // own tab chain never leaves the focus here. OK scans, and the
            // keys always go back to the list (the button is disabled while
            // scanning and would lose the focus).
            ThemedButton {
                id: scanButton
                variant: "primary"
                iconName: "refresh"
                text: root.scanner.scanning ? qsTr("Scanning…") : qsTr("Scan all")
                enabled: !root.scanner.scanning
                focusPolicy: Qt.NoFocus
                keyFocus: activeFocus
                onClicked: root.scanner.scanAll()
                Keys.onPressed: (event) => {
                    switch (event.key) {
                    case Qt.Key_Return: case Qt.Key_Enter: case Qt.Key_Select: case Qt.Key_Space:
                        root.scanner.scanAll()
                        root.leaveRequested()
                        break
                    case Qt.Key_Tab: case Qt.Key_Backtab: case Qt.Key_Down:
                    case Qt.Key_Escape: case Qt.Key_Backspace: case Qt.Key_Back:
                        root.leaveRequested()
                        break
                    default: return
                    }
                    event.accepted = true
                }
            }
        }

        Flow {
            Layout.fillWidth: true
            spacing: Theme.sp2

            Repeater {
                model: ["4K", "1080p", "720p", "SD"]
                FilterChip {
                    required property string modelData
                    text: modelData
                    checked: root.proxy.resolutions.indexOf(modelData) >= 0
                    onToggled: root.proxy.resolutions = root.toggle(root.proxy.resolutions, modelData, checked)
                }
            }
            Rectangle { width: 1; height: Theme.fs(28); color: Theme.outlineVariant }
            Repeater {
                model: ["HEVC", "H.264", "AV1"]
                FilterChip {
                    required property string modelData
                    text: modelData
                    checked: root.proxy.codecs.indexOf(modelData) >= 0
                    onToggled: root.proxy.codecs = root.toggle(root.proxy.codecs, modelData, checked)
                }
            }
            FilterChip {
                text: "HDR"
                checked: root.proxy.hdrOnly
                onToggled: root.proxy.hdrOnly = checked
            }
            Rectangle { width: 1; height: Theme.fs(28); color: Theme.outlineVariant }
            FilterChip {
                text: qsTr("Online only")
                checked: root.proxy.onlineOnly
                onToggled: root.proxy.onlineOnly = checked
            }
            FilterChip {
                text: qsTr("Duplicates (%1)").arg(root.library.duplicateCount)
                visible: root.library.duplicateCount > 0 || checked
                checked: root.proxy.duplicatesOnly
                onToggled: root.proxy.duplicatesOnly = checked
            }
        }
    }
}
