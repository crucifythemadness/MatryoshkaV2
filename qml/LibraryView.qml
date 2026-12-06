import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Library mode (keyboard + mouse): scan folders | library | details.
// Panel widths are user-resizable and persisted per display mode (windowed
// and full screen keep separate sets in config.json) as soon as a drag ends.
Item {
    id: root

    property FoldersModel foldersModel
    property LibraryModel library
    property LibraryFilterProxy proxy
    property ScanController scanner
    property TmdbController tmdb
    property AppConfig appConfig
    // "table" | "grid" | "cards".
    // Series are always a table: their poster wall is the Media Center.
    readonly property bool seriesMode: proxy.mediaType === "episode"
    readonly property string viewMode: seriesMode ? "table"
        : appConfig.revision >= 0 ? appConfig.sectionValue("library", "viewMode") : "table"
    property bool fullscreenLayout: false
    property string selectedId

    signal notify(string message, bool isError)
    signal playRequested(string fileId)
    signal wakeRequested(string volumeId)

    function applyLayout() {
        foldersPanel.SplitView.preferredWidth =
            appConfig.layoutValue(fullscreenLayout, "foldersPanel", Theme.fs(360))
        detailsPane.SplitView.preferredWidth =
            appConfig.layoutValue(fullscreenLayout, "detailsPane", Theme.fs(420))
    }

    function saveLayout() {
        appConfig.setLayoutValue(fullscreenLayout, "foldersPanel", Math.round(foldersPanel.width))
        appConfig.setLayoutValue(fullscreenLayout, "detailsPane", Math.round(detailsPane.width))
    }

    onFullscreenLayoutChanged: applyLayout()
    Component.onCompleted: applyLayout()

    // After switching over from the Media Center (remote: Red = Ctrl+1) the keys
    // go to the visible list, so the arrows move the selection and the details
    // pane follows. Besides the list only "Scan all" takes part (focusScanAll).
    function focusList() {
        if (viewMode === "grid") libraryGrid.forceActiveFocus()
        else if (viewMode === "cards") libraryCards.forceActiveFocus()
        else libraryTable.focusList()
    }

    // Tab (remote: Yellow) from the list reaches "Scan all"; OK scans, Tab
    // or Back returns. While a scan runs the keys stay on the list.
    function focusScanAll() {
        if (!scanner.scanning)
            toolbar.scanButton.forceActiveFocus()
    }

    // The details must always belong to a listed movie: when a search or filter
    // hides the selected one, the first match takes its place. Deferred so the
    // check runs once after a filter change, not for every removed row range.
    function keepSelectionVisible() {
        if (selectedId && proxy.rowOfId(selectedId) < 0)
            selectedId = proxy.count > 0 ? proxy.idAt(0) : ""
    }
    Connections {
        target: root.proxy
        function onCountChanged() { Qt.callLater(root.keepSelectionVisible) }
        function onLayoutChanged() { Qt.callLater(root.keepSelectionVisible) }
        function onModelReset() { Qt.callLater(root.keepSelectionVisible) }
    }

    Shortcut {
        sequences: [StandardKey.Find]
        enabled: root.visible
        onActivated: { toolbar.searchField.forceActiveFocus(); toolbar.searchField.selectAll() }
    }
    Shortcut {
        sequences: [StandardKey.Refresh] // F5
        enabled: root.visible && !root.scanner.scanning
        onActivated: root.scanner.scanAll()
    }

    SplitView {
        anchors.fill: parent
        orientation: Qt.Horizontal

        onResizingChanged: if (!resizing) root.saveLayout()

        handle: Rectangle {
            implicitWidth: 6
            color: SplitHandle.pressed ? Theme.primaryContainer
                 : SplitHandle.hovered ? Theme.outlineVariant : Theme.surface
        }

        FoldersPanel {
            id: foldersPanel
            SplitView.minimumWidth: Theme.fs(260)
            SplitView.maximumWidth: Math.max(Theme.fs(260), root.width * 0.4)
            model: root.foldersModel
            library: root.library
            scanner: root.scanner
            onNotify: (message, isError) => root.notify(message, isError)
            onWakeRequested: (volumeId) => root.wakeRequested(volumeId)
        }

        ColumnLayout {
            SplitView.fillWidth: true
            SplitView.minimumWidth: Theme.fs(560)
            spacing: 0

            LibraryToolbar {
                id: toolbar
                Layout.fillWidth: true
                proxy: root.proxy
                library: root.library
                scanner: root.scanner
                appConfig: root.appConfig
                onLeaveRequested: root.focusList()
            }
            ScanProgressBar {
                Layout.fillWidth: true
                scanner: root.scanner
            }
            TmdbProgressLine {
                Layout.fillWidth: true
                tmdb: root.tmdb
            }

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                LibraryGrid {
                    id: libraryGrid
                    Keys.onTabPressed: root.focusScanAll()
                    Keys.onBacktabPressed: root.focusScanAll()
                    anchors.fill: parent
                    anchors.margins: Theme.sp2
                    visible: root.library.totalCount > 0 && root.viewMode === "grid"
                    proxy: root.proxy
                    selectedId: root.selectedId
                    onSelectRequested: (fileId) => root.selectedId = fileId
                    onActivated: (fileId) => root.playRequested(fileId)
                }

                LibraryCardList {
                    id: libraryCards
                    Keys.onTabPressed: root.focusScanAll()
                    Keys.onBacktabPressed: root.focusScanAll()
                    anchors.fill: parent
                    anchors.margins: Theme.sp2
                    visible: root.library.totalCount > 0 && root.viewMode === "cards"
                    proxy: root.proxy
                    selectedId: root.selectedId
                    onSelectRequested: (fileId) => root.selectedId = fileId
                    onActivated: (fileId) => root.playRequested(fileId)
                }

                LibraryTable {
                    id: libraryTable
                    Keys.onTabPressed: root.focusScanAll()
                    Keys.onBacktabPressed: root.focusScanAll()
                    anchors.fill: parent
                    visible: root.library.totalCount > 0 && root.viewMode !== "grid" && root.viewMode !== "cards"
                    proxy: root.proxy
                    appConfig: root.appConfig
                    fullscreenLayout: root.fullscreenLayout
                    selectedId: root.selectedId
                    onSelectRequested: (fileId) => root.selectedId = fileId
                    onActivated: (fileId) => root.playRequested(fileId)
                }

                EmptyState {
                    anchors.centerIn: parent
                    width: Math.min(parent.width - 2 * Theme.sp8, Theme.fs(520))
                    visible: root.library.totalCount === 0
                    imageSource: "qrc:/qt/qml/MatryoshkaV2/resources/icons/matryoshka.svg"
                    title: root.foldersModel.count === 0 ? qsTr("Welcome to MatryoshkaV2") : qsTr("Your library is empty")
                    text: root.foldersModel.count === 0
                          ? qsTr("Add the folders that contain your movies – local disks, USB drives or network shares. MatryoshkaV2 remembers each drive by its ID, so movies stay searchable even when the drive is unplugged.")
                          : qsTr("Press \"Scan all\" (F5) to read the movies in your scan folders.")
                }
                EmptyState {
                    anchors.centerIn: parent
                    width: Math.min(parent.width - 2 * Theme.sp8, Theme.fs(520))
                    visible: root.library.totalCount > 0 && root.proxy.count === 0
                    iconName: "search"
                    readonly property bool noneOfKind: root.seriesMode ? root.library.episodeCount === 0
                                                                       : root.library.movieCount === 0
                    title: noneOfKind ? (root.seriesMode ? qsTr("No series yet") : qsTr("No movies yet"))
                                      : (root.seriesMode ? qsTr("No episodes match") : qsTr("No movies match"))
                    text: !noneOfKind ? qsTr("Try fewer search words or turn off some filters.")
                          : root.seriesMode
                            ? qsTr("Episodes are recognised by \"S01E02\" or \"1x02\" in the file name, or by a \"Season 01\" folder.")
                            : qsTr("Everything in your scan folders was recognised as series episodes.")
                }
            }
        }

        DetailsPane {
            id: detailsPane
            SplitView.minimumWidth: Theme.fs(300)
            SplitView.maximumWidth: Math.max(Theme.fs(300), root.width * 0.45)
            library: root.library
            fileId: root.selectedId
            tmdbUsable: root.tmdb.usable
            onPlayRequested: (fileId) => root.playRequested(fileId)
            onFixMatchRequested: (fileId) => fixMatchDialog.openFor(fileId)
        }
    }

    FixMatchDialog {
        id: fixMatchDialog
        tmdb: root.tmdb
        library: root.library
    }
}
