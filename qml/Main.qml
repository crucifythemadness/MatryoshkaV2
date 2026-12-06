import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window

// Composition root: creates the C++ models/controllers and wires them to the
// views. Also owns the window logic:
//  * "Full screen" = frameless window covering the screen's *available* area,
//    so the taskbar stays reachable (no kiosk mode). With "Keep the taskbar
//    visible" off it covers the whole display; Windows then puts the taskbar
//    behind it while MatryoshkaV2 is active. F11 toggles.
//  * Windowed geometry is restored from config.json and saved (debounced).
//  * The window starts hidden and is shown once the geometry is applied, so
//    it never flashes at a default position.
ApplicationWindow {
    id: root

    property bool pseudoFullscreen: false
    property string fullscreenScreen: ""
    property string mode: "library"          // "library" | "mediacenter"
    // Coming back from the Media Center (e.g. the remote's Red button) the keys
    // go to the Library's list, so the arrows browse the details there too.
    onModeChanged: if (mode === "library") Qt.callLater(libraryView.focusList)
    property bool layoutSettled: false

    title: BuildInfo.name
    visibility: Window.Hidden
    flags: pseudoFullscreen ? (Qt.Window | Qt.FramelessWindowHint) : Qt.Window
    color: Theme.surface
    minimumWidth: 1024
    minimumHeight: 640
    font.family: Theme.fontFamilyBody

    AppConfig { id: appConfig }
    FoldersModel {
        id: foldersModel
        pollSeconds: appConfig.revision >= 0 ? appConfig.sectionValue("scan", "pollSeconds") : 5
    }
    // The display stays on while the integrated player plays (paused: it may
    // sleep as usual). MPC-HC and the external mpv do this themselves.
    // While the display is off, MatryoshkaV2 waits minimized: nothing is drawn
    // while the HDMI link through the receiver drops (see displaykeepawake.h).
    DisplayKeepAwake {
        window: root
        active: playerView.active && !playerView.paused
        onDisplayOnChanged: displayOn ? root.restoreAfterDisplayOff() : root.minimizeForDisplayOff()
    }
    property bool minimizedForDisplay: false
    // Brought back by hand (taskbar) before the display reported "on".
    onVisibilityChanged: {
        if (root.visibility !== Window.Minimized && root.visibility !== Window.Hidden)
            minimizedForDisplay = false
    }

    // Only when MatryoshkaV2 is in front: behind a paused MPC-HC it stays put,
    // and waking the display must not pull it over the player.
    function minimizeForDisplayOff() {
        if (!root.active || root.visibility === Window.Minimized || root.visibility === Window.Hidden)
            return
        minimizedForDisplay = true
        console.info("window: minimized while the display is off")
        WindowHelper.minimizeWithoutActivation(root)
    }

    function restoreAfterDisplayOff() {
        if (!minimizedForDisplay)
            return
        minimizedForDisplay = false
        console.info("window: restored, the display is on")
        restoreWindow()
    }
    LibraryModel {
        id: libraryModel
        folders: foldersModel
    }
    LibraryFilterProxy {
        id: libraryProxy
        library: libraryModel
        sortKey: appConfig.sectionValue("library", "sortKey")
        sortAscending: appConfig.sectionValue("library", "sortAscending")
        mediaType: appConfig.sectionValue("library", "mediaType")   // Movies / Series switch
    }
    ScanController {
        id: scanController
        appConfig: appConfig
        folders: foldersModel
        library: libraryModel
        onMessage: (text, isError) => toast.show(text, isError)
    }
    TmdbController {
        id: tmdbController
        appConfig: appConfig
        library: libraryModel
        onMessage: (text, isError) => toast.show(text, isError)
    }
    // Media Center has its own filters/sorting: only playable (online) movies.
    // Series are shown per show (SeriesModel), never as single episodes.
    LibraryFilterProxy {
        id: mediaCenterProxy
        library: libraryModel
        onlineOnly: true
        mediaType: "movie"
        sortKey: appConfig.sectionValue("mediacenter", "sortKey")
        sortAscending: appConfig.sectionValue("mediacenter", "sortAscending")
    }
    // Media Center series wall: the episodes grouped into shows.
    SeriesModel {
        id: seriesModel
        library: libraryModel
    }
    SeriesFilterProxy {
        id: mediaCenterSeriesProxy
        series: seriesModel
        onlineOnly: true
        sortKey: appConfig.sectionValue("mediacenter", "sortKey")
        sortAscending: appConfig.sectionValue("mediacenter", "sortAscending")
    }
    PlayerController {
        id: playerController
        appConfig: appConfig
        library: libraryModel
        onMessage: (text, isError) => toast.show(text, isError)
        // Emitted once the player window is visible (or after a fallback
        // timeout), only when "minimize while playing" is on.
        onMinimizeRequested: {
            root.minimizedForPlayback = true
            // Not showMinimized(): that activates this window, and the
            // full-screen player would lose focus and minimize itself.
            WindowHelper.minimizeWithoutActivation(root)
        }
        // The player is closed (a hand-over to a running instance is waited for
        // in PlayerController), so come back if we stepped aside for it.
        onPlaybackFinished: {
            if (root.minimizedForPlayback)
                root.restoreAfterPlayback()
        }
        // "mpv integrated": the movie plays in this window (PlayerView).
        onEmbeddedPlayRequested: (fileId, filePath, title, startMs) => {
            root.focusBeforePlayer = root.activeFocusItem
            root.enterPlayerScreen()
            if (!playerView.open(fileId, filePath, title, startMs))
                root.leavePlayerScreen()
        }
    }

    // Play: movies stopped partway with mpv ask "Resume / Start over" first.
    ResumeDialog {
        id: resumeDialog
        onChosen: (fileId, startMs) => playerController.play(fileId, root.currentScreenName(), startMs)
    }

    BackupRestoreController { id: backupController }

    property bool minimizedForPlayback: false

    function playFile(fileId) {
        const offer = playerController.resumeOffer(fileId)
        if (offer.offer)
            resumeDialog.ask(fileId, libraryModel.details(fileId).title || "", offer)
        else
            playerController.play(fileId, currentScreenName(), 0)
    }

    // ── Integrated player ────────────────────────────────────────────────
    // With the player's "Full screen" option the video covers the whole
    // display, taskbar included, whatever "Keep the taskbar visible" says.
    property bool playerScreen: false
    property bool fullscreenBeforePlayer: false
    property var focusBeforePlayer: null

    function enterPlayerScreen() {
        if (!appConfig.sectionValue("player", "fullscreen"))
            return
        fullscreenBeforePlayer = pseudoFullscreen
        playerScreen = true
        enterFullscreen(pseudoFullscreen ? fullscreenScreen : currentScreenName())
    }

    function leavePlayerScreen() {
        if (playerScreen) {
            playerScreen = false
            if (fullscreenBeforePlayer)
                enterFullscreen(fullscreenScreen)
            else
                enterWindowed()
        }
        if (focusBeforePlayer)
            focusBeforePlayer.forceActiveFocus()
        focusBeforePlayer = null
    }

    // Closing MatryoshkaV2 during a movie keeps its position.
    onClosing: playerView.stop()

    function restoreAfterPlayback() {
        minimizedForPlayback = false
        restoreWindow()
    }

    // Back from minimized, in the full-screen / windowed state it had (the
    // screen may have changed meanwhile).
    function restoreWindow() {
        WindowHelper.restoreToForeground(root)
        if (pseudoFullscreen)
            enterFullscreen(WindowHelper.hasScreen(fullscreenScreen) ? fullscreenScreen
                                                                     : WindowHelper.primaryScreenName())
        else
            root.visibility = Window.Windowed
        root.raise()
        root.requestActivate()
    }

    Binding { target: Theme; property: "fontScale"; value: appConfig.fontScale }

    // ── Window placement ─────────────────────────────────────────────────
    function currentScreenName() {
        return WindowHelper.screenAt(root.x + root.width / 2, root.y + root.height / 2)
               || WindowHelper.primaryScreenName()
    }

    function savedScreenName() {
        const geo = appConfig.windowGeometry
        return (geo.screen && WindowHelper.hasScreen(geo.screen)) ? geo.screen
                                                                  : WindowHelper.primaryScreenName()
    }

    // The spec's minimum full-screen resolution is 1920x1080 (device pixels).
    function supportsFullscreen(screenName) {
        const s = WindowHelper.physicalSize(screenName)
        return s.width >= 1920 && s.height >= 1080
    }

    function enterFullscreen(screenName) {
        const g = appConfig.fullscreenKeepTaskbar && !playerScreen ? WindowHelper.availableGeometry(screenName)
                                                                   : WindowHelper.screenGeometry(screenName)
        pseudoFullscreen = true
        fullscreenScreen = screenName
        root.x = g.x; root.y = g.y; root.width = g.width; root.height = g.height
        root.visibility = Window.Windowed
    }

    function windowedGeometry() {
        const geo = appConfig.windowGeometry
        const avail = WindowHelper.availableGeometry(savedScreenName())
        const w = Math.min(Math.max(geo.configured ? geo.width : avail.width * 0.8, minimumWidth), avail.width)
        const h = Math.min(Math.max(geo.configured ? geo.height : avail.height * 0.8, minimumHeight), avail.height)
        let x = geo.configured ? geo.x : avail.x + (avail.width - w) / 2
        let y = geo.configured ? geo.y : avail.y + (avail.height - h) / 2
        if (!WindowHelper.screenAt(x + w / 2, y + h / 2)) { // mostly off-screen: center
            x = avail.x + (avail.width - w) / 2
            y = avail.y + (avail.height - h) / 2
        }
        return Qt.rect(Math.round(x), Math.round(y), Math.round(w), Math.round(h))
    }

    function enterWindowed() {
        const g = windowedGeometry()
        pseudoFullscreen = false
        root.x = g.x; root.y = g.y; root.width = g.width; root.height = g.height
        root.visibility = Window.Windowed
    }

    function toggleFullscreen() {
        if (pseudoFullscreen)
            enterWindowed()
        else if (supportsFullscreen(currentScreenName()))
            enterFullscreen(currentScreenName())
        else
            toast.show(qsTr("Full screen needs a display of at least 1920×1080."), true)
    }

    function scheduleGeometrySave() {
        if (layoutSettled && !pseudoFullscreen)
            saveGeometryTimer.restart()
    }

    // A second start (Start menu, the remote's hotkey) reached this instance.
    // "--mediacenter" means: sofa use, so Media Center in full screen.
    function activateFromOutside(mediaCenter) {
        if (mediaCenter) {
            mode = "mediacenter"
            if (!pseudoFullscreen && supportsFullscreen(currentScreenName()))
                enterFullscreen(currentScreenName())
        }
        WindowHelper.restoreToForeground(root)
        root.raise()
        root.requestActivate()
    }

    Connections {
        target: InstanceChannel
        function onActivationRequested(mediaCenter) { root.activateFromOutside(mediaCenter) }
    }

    Component.onCompleted: {
        MediaInfoStatus.load(appConfig.sectionValue("mediainfo", "libraryPath"))
        const remoteStart = InstanceChannel.startInMediaCenter
        mode = remoteStart ? "mediacenter" : appConfig.startMode
        const screenName = savedScreenName()
        if (!appConfig.startFullscreen && !remoteStart) {
            enterWindowed()
        } else if (supportsFullscreen(screenName)) {
            enterFullscreen(screenName)
        } else {
            enterWindowed()
            toast.show(qsTr("The display is smaller than 1920×1080 – starting in a window."), false)
        }
        settleTimer.start()
    }

    onXChanged: scheduleGeometrySave()
    onYChanged: scheduleGeometrySave()
    onWidthChanged: scheduleGeometrySave()
    onHeightChanged: scheduleGeometrySave()

    Timer { id: settleTimer; interval: 800; onTriggered: root.layoutSettled = true }

    Timer {
        id: saveGeometryTimer
        interval: 500
        onTriggered: {
            if (!root.pseudoFullscreen && root.visibility === Window.Windowed)
                appConfig.saveWindowGeometry(root.x, root.y, root.width, root.height, root.currentScreenName())
        }
    }

    // Settings › General › "Keep the taskbar visible" applies at once.
    property bool keepTaskbar: appConfig.fullscreenKeepTaskbar
    onKeepTaskbarChanged: if (pseudoFullscreen) enterFullscreen(fullscreenScreen)

    // Taskbar moved / screen resolution changed while in full screen.
    Connections {
        target: WindowHelper
        function onScreensChanged() {
            // Minimized while the display is off: the screen comes and goes
            // with the HDMI link; restoreWindow() places the window afterwards.
            if (root.pseudoFullscreen && !root.minimizedForDisplay)
                root.enterFullscreen(WindowHelper.hasScreen(root.fullscreenScreen)
                                     ? root.fullscreenScreen : WindowHelper.primaryScreenName())
        }
    }

    Shortcut { sequence: "F11"; onActivated: root.toggleFullscreen() }
    Shortcut { sequence: "Ctrl+1"; onActivated: root.mode = "library" }
    Shortcut { sequence: "Ctrl+2"; onActivated: root.mode = "mediacenter" }
    Shortcut { sequence: "Ctrl+,"; onActivated: settingsDialog.open() }
    Shortcut { sequence: "F1"; onActivated: aboutDialog.open() }
    Shortcut { sequence: "Shift+F1"; onActivated: aboutDialog.openPage("remote") }

    // ── Content ──────────────────────────────────────────────────────────
    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TopBar {
            Layout.fillWidth: true
            mode: root.mode
            fullscreen: root.pseudoFullscreen
            onModeSelected: (newMode) => root.mode = newMode
            onFullscreenToggled: root.toggleFullscreen()
            onSettingsRequested: settingsDialog.open()
            onAboutRequested: aboutDialog.open()
            onMinimizeRequested: root.showMinimized()
            onCloseRequested: root.close()
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: root.mode === "library" ? 0 : 1

            LibraryView {
                id: libraryView
                foldersModel: foldersModel
                library: libraryModel
                proxy: libraryProxy
                scanner: scanController
                tmdb: tmdbController
                appConfig: appConfig
                fullscreenLayout: root.pseudoFullscreen
                onNotify: (message, isError) => toast.show(message, isError)
                onPlayRequested: (fileId) => root.playFile(fileId)
                onWakeRequested: (volumeId) => wakeDialog.openFor(volumeId)
            }

            MediaCenterView {
                library: libraryModel
                proxy: mediaCenterProxy
                series: seriesModel
                seriesProxy: mediaCenterSeriesProxy
                folders: foldersModel
                appConfig: appConfig
                onPlayRequested: (fileId) => root.playFile(fileId)
                onWakeRequested: (volumeId) => wakeDialog.openFor(volumeId)
            }
        }
    }

    SettingsDialog {
        id: settingsDialog
        appConfig: appConfig
        player: playerController
        tmdb: tmdbController
        backup: backupController
        screenName: root.currentScreenName()
    }

    AboutDialog { id: aboutDialog }

    // Above all views and the top bar; dialogs and the toast stay on top of it.
    PlayerView {
        id: playerView
        anchors.fill: parent
        z: 10
        player: playerController
        library: libraryModel
        closeAtEnd: appConfig.revision >= 0 && appConfig.sectionValue("player", "closeAfterPlayback") === true
        onClosed: root.leavePlayerScreen()
        onErrorOccurred: (text) => toast.show(text, true)
    }

    // Wake-on-LAN for sleeping network shares (folder rows, Media Center).
    WakeController {
        id: wakeController
        folders: foldersModel
        onFinished: (success, hostName) => {
            if (success)
                toast.show(qsTr("%1 is awake.").arg(hostName), false)
        }
    }
    WakeDialog {
        id: wakeDialog
        wake: wakeController
    }

    Toast { id: toast }
}
