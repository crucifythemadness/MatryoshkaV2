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

    function toggle(list, value, on) {
        const copy = list.filter(v => v !== value)
        if (on) copy.push(value)
        return copy
    }

    implicitHeight: content.implicitHeight + 2 * Theme.sp3
    color: Theme.surfaceContainerLow

    // View modes: only the table exists today; the poster grid follows with
    // TMDB covers (M4), the card list in version 2 (docs/ROADMAP.md).
    component ViewModeButton: IconButton {
        property string mode
        property string label
        readonly property bool active: root.appConfig.revision >= 0
                                       && root.appConfig.sectionValue("library", "viewMode") === mode
        buttonSize: Theme.fs(30)
        iconColor: active ? Theme.primary : Theme.fgSurfaceVariant
        tooltip: enabled ? label : label + " – " + qsTr("coming later")
        onClicked: root.appConfig.setSectionValue("library", "viewMode", mode)
    }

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
                text: root.proxy.count === root.library.totalCount
                      ? qsTr("%n movie(s)", "", root.library.totalCount)
                      : qsTr("%1 of %2").arg(root.proxy.count).arg(root.library.totalCount)
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.monoMd
                color: Theme.fgSurfaceVariant
            }

            Item { Layout.fillWidth: true }

            Row {
                spacing: 2
                ViewModeButton { mode: "table"; label: qsTr("Table"); iconName: "library" }
                ViewModeButton { mode: "grid"; label: qsTr("Poster grid"); iconName: "mediacenter" }
                ViewModeButton { mode: "cards"; label: qsTr("Card list"); iconName: "folder"; enabled: false }
            }

            ThemedButton {
                variant: "primary"
                iconName: "refresh"
                text: root.scanner.scanning ? qsTr("Scanning…") : qsTr("Scan all")
                enabled: !root.scanner.scanning
                onClicked: root.scanner.scanAll()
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
