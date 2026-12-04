import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The integrated player ("mpv integrated", Settings › Player). It covers the
// whole window while a movie plays. The controls fade out after 3 s and come
// back with the mouse or any key.
// Keys (same map as About › Remote control):
//   OK / Space / Play/Pause / Ctrl+P   pause, resume      Left / Right  -10 s / +10 s
//   Media Play / Media Pause            play / pause       Up / Down     +1 min / -1 min
//   Back / Esc / Stop / Ctrl+Shift+S    stop               Tab (Yellow)  next audio track
//   F3 (Blue)                           next subtitles (incl. off)
// Mouse: click = pause/resume, right click = stop.
FocusScope {
    id: root

    property PlayerController player
    property LibraryModel library
    property bool closeAtEnd: true
    property string fileId
    property string title
    readonly property bool active: fileId.length > 0
    readonly property bool paused: video.paused
    // MediaInfo's audio tracks of the movie (format, channels, bitRate), in
    // stream order; mpv's audio track `index` points into this list.
    readonly property var audioInfo: library && fileId.length > 0 && library.revision >= 0
                                     ? (library.details(fileId).audio || []) : []

    // "DTS-HD Master Audio 5.1 · 2304 kbps → receiver". The library knows the
    // commercial name (incl. Atmos / DTS:X) and the bitrate; mpv only says
    // which family goes out. Without a matching library track mpv's own
    // profile name is used.
    function passthroughText(format, tracks, info) {
        const track = tracks.find(t => t.selected)
        const lib = track && track.index < info.length ? info[track.index] : null
        const isDts = format.indexOf("DTS") >= 0
        const libFormat = lib ? lib.format || "" : ""
        const sameFamily = isDts ? libFormat.indexOf("DTS") >= 0
                                 : /Dolby|AC-3|TrueHD|MLP/i.test(libFormat)
        let parts
        if (lib && sameFamily && !(format === "DTS" && libFormat.indexOf("DTS-HD") >= 0)) {
            parts = [libFormat, lib.channels]
            if (lib.bitRate > 0)
                parts = [parts.filter(s => s).join(" "), Theme.formatAudioBitRate(lib.bitRate)]
            return qsTr("%1 → receiver").arg(parts.filter(s => s).join(" · "))
        }
        // DTS-HD with only "DTS" switched on: the core goes out, not the HD part.
        const name = lib && sameFamily ? qsTr("DTS core") : (track && track.codecProfile) || format
        return qsTr("%1 → receiver").arg([name, track ? track.channels : ""].filter(s => s).join(" "))
    }

    signal closed(string fileId)
    signal errorOccurred(string text)

    visible: active

    function open(id, path, movieTitle, startMs) {
        video.options = player.embeddedOptions()
        // Visible first: the video item renders its first frame (and creates
        // mpv's render context) only while it is shown.
        fileId = id
        title = movieTitle
        if (!video.load(path, startMs)) {
            fileId = ""
            return false
        }
        forceActiveFocus()
        showControls()
        return true
    }
    function stop() { close() }
    function close() {
        if (!active)
            return
        if (video.active)
            video.stop()   // emits finished -> the position is stored
        const id = fileId
        fileId = ""
        closed(id)
    }

    function showControls() { controls.shown = true; hideTimer.restart() }
    function osd(text) { osdText.text = text; osdBox.opacity = 1; osdTimer.restart() }
    function formatTime(ms) {
        const t = Math.max(0, Math.floor(ms / 1000))
        const h = Math.floor(t / 3600), m = Math.floor(t / 60) % 60, s = t % 60
        const two = v => (v < 10 ? "0" : "") + v
        return h > 0 ? h + ":" + two(m) + ":" + two(s) : m + ":" + two(s)
    }
    function seekBy(seconds) {
        video.seek(seconds)
        osd((seconds > 0 ? "+" : "−") + Math.abs(seconds) + " s")
    }
    // Next track; subtitles also cycle through "off".
    function cycleTrack(tracks, withOff) {
        if (tracks.length === 0)
            return withOff ? osd(qsTr("No subtitles")) : osd(qsTr("Only one audio track"))
        let i = tracks.findIndex(t => t.selected)
        i = i + 1
        if (withOff && i === tracks.length) {
            video.setSubtitle(0)
            return osd(qsTr("Subtitles off"))
        }
        const next = tracks[i % tracks.length]
        if (withOff) video.setSubtitle(next.id); else video.setAudio(next.id)
        osd((withOff ? qsTr("Subtitles: %1") : qsTr("Audio: %1")).arg(next.label))
    }

    Keys.onPressed: (event) => {
        showControls()
        const ctrl = event.modifiers & Qt.ControlModifier
        const shift = event.modifiers & Qt.ShiftModifier
        switch (event.key) {
        case Qt.Key_MediaPlay: case Qt.Key_Play: video.play(); break
        case Qt.Key_MediaPause: video.pause(); break
        case Qt.Key_MediaTogglePlayPause: case Qt.Key_Space: case Qt.Key_Return:
        case Qt.Key_Enter: case Qt.Key_Select: video.togglePause(); break
        case Qt.Key_P: if (ctrl) video.togglePause(); break
        case Qt.Key_MediaStop: case Qt.Key_Escape: case Qt.Key_Backspace: case Qt.Key_Back: root.stop(); break
        case Qt.Key_S: if (ctrl && shift) root.stop(); break
        case Qt.Key_Left: seekBy(-10); break
        case Qt.Key_Right: seekBy(10); break
        case Qt.Key_Up: seekBy(60); break
        case Qt.Key_Down: seekBy(-60); break
        case Qt.Key_Tab: cycleTrack(video.audioTracks, false); break
        case Qt.Key_F3: cycleTrack(video.subtitleTracks, true); break
        case Qt.Key_M: video.toggleMute(); break
        default: return   // Ctrl+1/2, F11, Alt+F4 ... keep working
        }
        event.accepted = true
    }

    Rectangle { anchors.fill: parent; color: "black" }

    MpvItem {
        id: video
        anchors.fill: parent
        onFinished: (positionMs, durationMs, reachedEnd) => {
            root.player.embeddedStopped(root.fileId, positionMs, durationMs)
            if (reachedEnd && root.closeAtEnd)
                Qt.callLater(root.close)
            else if (reachedEnd)
                root.showControls()
        }
        onErrorOccurred: (text) => { root.errorOccurred(text); Qt.callLater(root.close) }
        onPausedChanged: if (paused) root.showControls(); else hideTimer.restart()
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        // The pointer itself is hidden by PointerHider after 3 s idle.
        onPositionChanged: root.showControls()
        onClicked: (mouse) => {
            root.forceActiveFocus()
            if (mouse.button === Qt.RightButton) root.stop()
            else { video.togglePause(); root.showControls() }
        }
    }

    Timer {
        id: hideTimer
        interval: 3000
        onTriggered: if (!video.paused && !seekArea.pressed) controls.shown = false
    }

    // Short message in the top right corner: seek steps, track changes.
    Rectangle {
        id: osdBox
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: Theme.sp8
        width: osdText.implicitWidth + 2 * Theme.sp5
        height: osdText.implicitHeight + 2 * Theme.sp3
        radius: Theme.radiusLg
        color: Theme.scrim
        opacity: 0
        Behavior on opacity { NumberAnimation { duration: Theme.animNormal } }
        Text {
            id: osdText
            anchors.centerIn: parent
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.fs(20)
            font.weight: Font.DemiBold
            color: Theme.fgSurface
        }
        Timer { id: osdTimer; interval: 1500; onTriggered: osdBox.opacity = 0 }
    }

    Item {
        id: controls
        property bool shown: true
        anchors.fill: parent
        opacity: shown ? 1 : 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: Theme.animNormal } }

        // Title over a dark band, so it stays readable on bright scenes.
        Rectangle {
            anchors { left: parent.left; right: parent.right; top: parent.top }
            height: titleText.implicitHeight + 2 * Theme.sp6
            gradient: Gradient {
                GradientStop { position: 0; color: Theme.scrim }
                GradientStop { position: 1; color: "transparent" }
            }
            Text {
                id: titleText
                anchors { left: parent.left; right: parent.right; top: parent.top; margins: Theme.sp6 }
                text: root.title
                elide: Text.ElideRight
                font.family: Theme.fontFamilyHeadline
                font.pixelSize: Theme.fs(26)
                font.weight: Font.Bold
                color: Theme.fgSurface
            }
        }

        Rectangle {
            id: bar
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
            height: barColumn.implicitHeight + 2 * Theme.sp5
            gradient: Gradient {
                GradientStop { position: 0; color: "transparent" }
                GradientStop { position: 0.35; color: Theme.scrim }
            }
            // Clicks on the bar must not reach the video's pause toggle.
            MouseArea { anchors.fill: parent; hoverEnabled: true; onPositionChanged: root.showControls() }

            ColumnLayout {
                id: barColumn
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: Theme.sp6 }
                spacing: Theme.sp3

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.sp4
                    Text {
                        text: root.formatTime(seekArea.pressed ? seekArea.previewMs : video.position)
                        font.family: Theme.fontFamilyMono
                        font.pixelSize: Theme.monoDisplay
                        color: Theme.fgSurface
                    }
                    Item {
                        id: seekArea
                        property bool pressed: seekMouse.pressed
                        property real previewMs: 0
                        Layout.fillWidth: true
                        Layout.preferredHeight: Theme.fs(28)
                        readonly property real fraction: video.duration > 0
                            ? Math.min(1, (pressed ? previewMs : video.position) / video.duration) : 0
                        Rectangle {
                            id: track
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width
                            height: Theme.fs(6)
                            radius: height / 2
                            color: Theme.surfaceContainerHighest
                            Rectangle {
                                width: parent.width * seekArea.fraction
                                height: parent.height
                                radius: parent.radius
                                color: Theme.primary
                            }
                        }
                        Rectangle {
                            x: track.width * seekArea.fraction - width / 2
                            anchors.verticalCenter: parent.verticalCenter
                            width: Theme.fs(16); height: width; radius: width / 2
                            color: Theme.primary
                            visible: video.duration > 0
                        }
                        MouseArea {
                            id: seekMouse
                            anchors.fill: parent
                            enabled: video.duration > 0
                            function msAt(x) { return Math.max(0, Math.min(1, x / width)) * video.duration }
                            onPressed: (mouse) => { seekArea.previewMs = msAt(mouse.x); root.showControls() }
                            onPositionChanged: (mouse) => { if (pressed) seekArea.previewMs = msAt(mouse.x) }
                            onReleased: (mouse) => { video.seekTo(msAt(mouse.x) / 1000); hideTimer.restart() }
                        }
                    }
                    Text {
                        text: video.duration > 0 ? root.formatTime(video.duration) : "–:––"
                        font.family: Theme.fontFamilyMono
                        font.pixelSize: Theme.monoDisplay
                        color: Theme.fgSurfaceVariant
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.sp2
                    readonly property int size: Theme.fs(52)

                    IconButton { buttonSize: parent.size; iconName: "seekback"; tooltip: qsTr("Back 10 s (←)"); iconColor: Theme.fgSurface; onClicked: root.seekBy(-10) }
                    IconButton {
                        buttonSize: parent.size
                        iconName: video.paused ? "play" : "pause"
                        tooltip: video.paused ? qsTr("Play (OK)") : qsTr("Pause (OK)")
                        iconColor: Theme.fgSurface
                        onClicked: video.togglePause()
                    }
                    IconButton { buttonSize: parent.size; iconName: "seekforward"; tooltip: qsTr("Forward 10 s (→)"); iconColor: Theme.fgSurface; onClicked: root.seekBy(10) }
                    IconButton { buttonSize: parent.size; iconName: "stop"; tooltip: qsTr("Stop (Back)"); iconColor: Theme.fgSurface; onClicked: root.stop() }

                    Item { Layout.fillWidth: true }

                    IconButton {
                        buttonSize: parent.size
                        iconName: "audio"
                        tooltip: qsTr("Next audio track (Tab)")
                        iconColor: Theme.fgSurface
                        enabled: video.audioTracks.length > 1
                        onClicked: root.cycleTrack(video.audioTracks, false)
                    }
                    IconButton {
                        buttonSize: parent.size
                        iconName: "subtitles"
                        tooltip: qsTr("Next subtitles (F3)")
                        iconColor: video.subtitleTracks.some(t => t.selected) ? Theme.primary : Theme.fgSurface
                        enabled: video.subtitleTracks.length > 0
                        onClicked: root.cycleTrack(video.subtitleTracks, true)
                    }
                    IconButton {
                        buttonSize: parent.size
                        iconName: video.muted ? "mute" : "volume"
                        tooltip: video.muted ? qsTr("Sound on (M)") : qsTr("Mute (M)")
                        iconColor: Theme.fgSurface
                        onClicked: video.toggleMute()
                    }
                    ThemedSlider {
                        visible: video.passthrough.length === 0
                        Layout.preferredWidth: Theme.fs(140)
                        from: 0; to: 100; stepSize: 5
                        value: video.volume
                        onMoved: video.setVolume(Math.round(value))
                    }
                    // Passthrough: the bitstream goes out untouched, so the
                    // volume is set on the receiver, not here. At least as wide
                    // as the slider it replaces; the spacer gives way first,
                    // the text is cut only when a narrow window has no room.
                    Text {
                        visible: video.passthrough.length > 0
                        Layout.preferredWidth: Math.max(Theme.fs(140), implicitWidth)
                        text: root.passthroughText(video.passthrough, video.audioTracks, root.audioInfo)
                        elide: Text.ElideRight
                        font.family: Theme.fontFamilyMono
                        font.pixelSize: Theme.monoMd
                        color: Theme.fgSurfaceVariant
                    }
                }
            }
        }
    }
}
