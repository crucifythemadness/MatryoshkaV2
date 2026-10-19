import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Media Center mode: everything is operable with the mouse alone. Shows only
// movies whose drive is online (the proxy has onlineOnly set). Quality chips,
// sort buttons and an A-Z strip replace typing; a click opens the details
// with a large Play button.
Rectangle {
    id: root

    property LibraryModel library
    property LibraryFilterProxy proxy        // onlineOnly: true
    property AppConfig appConfig

    signal playRequested(string fileId)

    readonly property var sortOptions: [
        { key: "title", label: qsTr("A–Z"), ascending: true },
        { key: "added", label: qsTr("Newest"), ascending: false },
        { key: "year", label: qsTr("Year"), ascending: false },
        { key: "played", label: qsTr("Last played"), ascending: false }
    ]

    function setSort(option) {
        proxy.sortKey = option.key
        proxy.sortAscending = option.ascending
        appConfig.setSectionValue("mediacenter", "sortKey", option.key)
        appConfig.setSectionValue("mediacenter", "sortAscending", option.ascending)
    }

    color: Theme.surfaceContainerLowest

    // Large, mouse-friendly toggle used for filters and sorting.
    component BigChip: AbstractButton {
        id: chip
        property bool active: false
        hoverEnabled: true
        focusPolicy: Qt.NoFocus
        implicitHeight: Theme.fs(44)
        leftPadding: Theme.sp5
        rightPadding: Theme.sp5
        background: Rectangle {
            radius: height / 2
            color: chip.active ? Theme.primaryContainer : chip.hovered ? Theme.p10 : Theme.surfaceContainer
            border.width: 1
            border.color: chip.active ? Theme.primaryContainer : Theme.outlineVariant
            Behavior on color { ColorAnimation { duration: Theme.animFast } }
        }
        contentItem: Text {
            text: chip.text
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.fs(16)
            font.weight: Font.DemiBold
            color: chip.active ? Theme.fgPrimaryContainer : Theme.fgSurface
            verticalAlignment: Text.AlignVCenter
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.sp6
        spacing: Theme.sp4

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp4

            Column {
                Text {
                    text: qsTr("Ready to play")
                    font.family: Theme.fontFamilyHeadline
                    font.pixelSize: Theme.fs(34)
                    font.weight: Font.ExtraBold
                    color: Theme.fgSurface
                }
                Text {
                    text: qsTr("%n movie(s) on connected drives", "", root.proxy.count)
                    font.family: Theme.fontFamilyBody
                    font.pixelSize: Theme.fs(16)
                    color: Theme.fgSurfaceVariant
                }
            }

            Item { Layout.fillWidth: true }

            Row {
                spacing: Theme.sp2
                Repeater {
                    model: [{ label: qsTr("All"), value: "" }, { label: "4K", value: "4K" },
                            { label: "1080p", value: "1080p" }, { label: "720p", value: "720p" }]
                    BigChip {
                        required property var modelData
                        text: modelData.label
                        active: modelData.value === "" ? root.proxy.resolutions.length === 0
                                                       : root.proxy.resolutions.indexOf(modelData.value) >= 0
                        onClicked: root.proxy.resolutions = modelData.value === "" ? [] : [modelData.value]
                    }
                }
                BigChip {
                    text: "HDR"
                    active: root.proxy.hdrOnly
                    onClicked: root.proxy.hdrOnly = !root.proxy.hdrOnly
                }
            }

            Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: Theme.fs(36); color: Theme.outlineVariant }

            Row {
                spacing: Theme.sp2
                Repeater {
                    model: root.sortOptions
                    BigChip {
                        required property var modelData
                        text: modelData.label
                        active: root.proxy.sortKey === modelData.key
                        onClicked: root.setSort(modelData)
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.sp3

            GridView {
                id: grid
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: root.proxy
                readonly property int columns: Math.max(3, Math.floor(width / Theme.fs(230)))
                cellWidth: Math.floor(width / columns)
                cellHeight: Math.round((cellWidth - 2 * Theme.sp3) * 1.5 + 2 * Theme.sp3 + Theme.fs(28))
                boundsBehavior: Flickable.StopAtBounds
                cacheBuffer: cellHeight * 2
                reuseItems: true
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded; width: Theme.fs(14) }

                delegate: MovieCard {
                    width: grid.cellWidth
                    height: grid.cellHeight
                    onClicked: detail.openFor(fileId)
                }
            }

            AlphabetStrip {
                Layout.fillHeight: true
                Layout.preferredWidth: Theme.fs(44)
                proxy: root.proxy
                available: root.library.revision >= 0 ? root.library.initials(true) : []
            }
        }
    }

    EmptyState {
        anchors.centerIn: parent
        width: Math.min(parent.width - 2 * Theme.sp8, Theme.fs(560))
        visible: root.proxy.count === 0
        iconName: "mediacenter"
        title: root.library.onlineCount === 0 ? qsTr("No movies on connected drives")
                                              : qsTr("No movies match")
        text: root.library.onlineCount === 0
              ? qsTr("Connect a drive with movies, or add and scan folders in Library mode.")
              : qsTr("Choose \"All\" or another letter to see more movies.")
    }

    MediaCenterDetail {
        id: detail
        anchors.fill: parent
        library: root.library
        onPlayRequested: (fileId) => root.playRequested(fileId)
    }
}
