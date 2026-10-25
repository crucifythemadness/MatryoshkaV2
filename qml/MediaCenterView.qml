import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Media Center mode: everything is operable with the mouse alone. Shows only
// what is on an online drive (both proxies have onlineOnly set). The Movies /
// Series switch picks the poster wall; quality chips (movies), sort buttons
// and an A-Z strip replace typing; a click opens the details with a large
// Play (movie) or Continue (show) button. The header uses one or two rows,
// whatever fits the window (small screens, large font, several Wake chips).
Rectangle {
    id: root

    property LibraryModel library
    property LibraryFilterProxy proxy        // movies, onlineOnly: true
    property SeriesModel series
    property SeriesFilterProxy seriesProxy   // shows, onlineOnly: true
    property FoldersModel folders            // sleeping network machines (Wake-on-LAN)
    property AppConfig appConfig

    signal playRequested(string fileId)
    signal wakeRequested(string volumeId)

    // Set once from config; the switch assigns it (and saves it).
    property string mediaType: appConfig.sectionValue("mediacenter", "mediaType")
    readonly property bool seriesMode: mediaType === "episode"
    readonly property var activeProxy: seriesMode ? seriesProxy : proxy

    readonly property var sortOptions: [
        { key: "title", label: qsTr("A–Z"), ascending: true },
        { key: "added", label: qsTr("Newest"), ascending: false },
        { key: "year", label: qsTr("Year"), ascending: false },
        { key: "played", label: qsTr("Last played"), ascending: false }
    ]

    function setSort(option) {   // both walls share the sort order
        for (const p of [proxy, seriesProxy]) {
            p.sortKey = option.key
            p.sortAscending = option.ascending
        }
        appConfig.setSectionValue("mediacenter", "sortKey", option.key)
        appConfig.setSectionValue("mediacenter", "sortAscending", option.ascending)
    }

    function setMediaType(kind) {
        mediaType = kind
        appConfig.setSectionValue("mediacenter", "mediaType", kind)
    }

    color: Theme.surfaceContainerLowest

    // The poster wall layout shared by movies and shows.
    component PosterWall: GridView {
        readonly property int columns: Math.max(3, Math.floor(width / Theme.fs(230)))
        cellWidth: Math.floor(width / columns)
        cellHeight: Math.round((cellWidth - 2 * Theme.sp3) * 1.5 + 2 * Theme.sp3 + Theme.fs(28))
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        cacheBuffer: cellHeight * 2
        reuseItems: true
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded; width: Theme.fs(14) }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.sp6
        spacing: Theme.sp4

        // One row when everything fits, otherwise two: title, switch and Wake
        // chips above, filters (left) and sorting (right) below. The chip groups
        // scroll sideways as a last resort, so the header never pushes the
        // poster wall and the A-Z strip out of the window.
        GridLayout {
            id: header
            readonly property bool wide: leftGroup.implicitWidth + columnSpacing + rightGroup.implicitWidth <= width
            Layout.fillWidth: true
            columns: wide ? 2 : 1
            columnSpacing: Theme.sp6
            rowSpacing: Theme.sp3

            RowLayout {
                id: leftGroup
                Layout.fillWidth: !header.wide
                Layout.minimumWidth: 0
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
                        text: root.seriesMode ? qsTr("%n show(s) on connected drives", "", root.seriesProxy.count)
                                              : qsTr("%n movie(s) on connected drives", "", root.proxy.count)
                        font.family: Theme.fontFamilyBody
                        font.pixelSize: Theme.fs(16)
                        color: Theme.fgSurfaceVariant
                    }
                }

                SegmentedControl {
                    Layout.leftMargin: Theme.sp4
                    segmentHeight: Theme.fs(44)
                    fontSize: Theme.fs(16)
                    value: root.mediaType
                    model: [{ label: qsTr("Movies"), value: "movie", icon: "mediacenter" },
                            { label: qsTr("Series"), value: "episode", icon: "library" }]
                    onActivated: (kind) => root.setMediaType(kind)
                }

                // A machine with network shares is asleep: its movies are missing
                // here. Only this part scrolls when there are many machines.
                ChipScroller {
                    id: wakeChips
                    visible: wakeRepeater.count > 0
                    Layout.leftMargin: Theme.sp2
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    Layout.maximumWidth: wakeChips.implicitWidth
                    Repeater {
                        id: wakeRepeater
                        model: root.folders ? root.folders.sleepingHosts : []
                        BigChip {
                            required property var modelData
                            text: qsTr("Wake %1").arg(modelData.host)
                            onClicked: root.wakeRequested(modelData.volumeId)
                        }
                    }
                }
            }

            ChipScroller {
                id: rightGroup
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                spacing: Theme.sp4

                Item { visible: header.wide; Layout.fillWidth: true }   // one row: chips to the right

                Row {
                    visible: !root.seriesMode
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

                // Only shown in one row, but always counted, so the width that
                // decides one or two rows is the same in both.
                Rectangle {
                    visible: !root.seriesMode
                    opacity: header.wide ? 1 : 0
                    Layout.preferredWidth: 1
                    Layout.preferredHeight: Theme.fs(36)
                    color: Theme.outlineVariant
                }

                Item { visible: !header.wide; Layout.fillWidth: true }  // two rows: sorting to the right

                Row {
                    spacing: Theme.sp2
                    Repeater {
                        model: root.sortOptions
                        BigChip {
                            required property var modelData
                            text: modelData.label
                            active: root.activeProxy.sortKey === modelData.key
                            onClicked: root.setSort(modelData)
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.sp3

            // Two walls, each keeps its own scroll position.
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                PosterWall {
                    id: movieWall
                    anchors.fill: parent
                    visible: !root.seriesMode
                    model: root.proxy
                    delegate: MovieCard {
                        width: movieWall.cellWidth
                        height: movieWall.cellHeight
                        onClicked: detail.openFor(fileId)
                    }
                }
                PosterWall {
                    id: showWall
                    anchors.fill: parent
                    visible: root.seriesMode
                    model: root.seriesProxy
                    delegate: SeriesCard {
                        width: showWall.cellWidth
                        height: showWall.cellHeight
                        onClicked: seriesDetail.openFor(showKey)
                    }
                }
            }

            AlphabetStrip {
                Layout.fillHeight: true
                Layout.preferredWidth: Theme.fs(44)
                proxy: root.activeProxy
                available: root.seriesMode
                           ? (root.series.revision >= 0 ? root.series.initials(true) : [])
                           : (root.library.revision >= 0 ? root.library.initials(true, "movie") : [])
            }
        }
    }

    EmptyState {
        anchors.centerIn: parent
        width: Math.min(parent.width - 2 * Theme.sp8, Theme.fs(560))
        visible: root.activeProxy.count === 0
        iconName: "mediacenter"
        readonly property bool filtered: root.activeProxy.initial !== ""
                                         || (!root.seriesMode && (root.proxy.resolutions.length > 0 || root.proxy.hdrOnly))
        title: filtered ? (root.seriesMode ? qsTr("No shows match") : qsTr("No movies match"))
                        : (root.seriesMode ? qsTr("No series on connected drives") : qsTr("No movies on connected drives"))
        text: filtered ? qsTr("Choose \"All\" or another letter to see more.")
                       : qsTr("Connect a drive, or add and scan folders in Library mode.")
    }

    MediaCenterDetail {
        id: detail
        anchors.fill: parent
        library: root.library
        onPlayRequested: (fileId) => root.playRequested(fileId)
    }

    MediaCenterSeriesDetail {
        id: seriesDetail
        anchors.fill: parent
        library: root.library
        series: root.series
        onPlayRequested: (fileId) => root.playRequested(fileId)
    }
}
