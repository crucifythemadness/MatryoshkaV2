import QtQuick
import QtQuick.Layouts

// "Remote control" page of the About dialog: which key to teach each button of
// an IR remote with a FLIRC USB receiver (it turns button presses into key
// presses), and what the key does here and in the player. Keep it in sync with
// MediaCenterView.wallKey, the Keys handlers of both detail overlays and the
// Shortcuts in Main.qml and PlayerView.qml (integrated player).
ColumnLayout {
    id: root
    spacing: Theme.sp4

    readonly property var rows: [
        { button: qsTr("Arrows"), keys: ["↑", "↓", "←", "→"],
          app: qsTr("Move between posters and episodes. Up from the top row reaches the header (Movies/Series, filters, sorting), Right from the last column the A–Z strip; Down or Left comes back"), player: qsTr("Seek, volume (depends on the player). mpv integrated: ←/→ 10 s, ↑/↓ 1 min") },
        { button: qsTr("OK"), keys: ["Enter"],
          app: qsTr("Open the details, play; choose in the header or the A–Z strip"), player: qsTr("mpv integrated: pause, resume") },
        { button: qsTr("Back"), keys: ["Backspace"],
          app: qsTr("Close the details, clear the letter filter"), player: qsTr("mpv integrated: stop") },
        { button: qsTr("Play"), keys: [qsTr("Media Play"), "Ctrl+P"],
          app: qsTr("Play the movie or the next episode at once"), player: qsTr("Play, resume") },
        { button: qsTr("Pause"), keys: [qsTr("Media Pause"), "Ctrl+P"],
          app: qsTr("Media Pause: –; Ctrl+P plays like Play"), player: qsTr("Pause") },
        { button: qsTr("Play / Pause (one button)"), keys: [qsTr("Media Play/Pause")],
          app: qsTr("Play the movie or the next episode at once"), player: qsTr("Pause, resume") },
        { button: qsTr("Stop"), keys: [qsTr("Media Stop"), "Ctrl+Shift+S"], app: "–", player: qsTr("Stop") },
        { button: qsTr("Red"), keys: ["Ctrl+1"], app: qsTr("Library mode"), player: "–" },
        { button: qsTr("Green"), keys: ["Ctrl+2"], app: qsTr("Media Center"), player: "–" },
        { button: qsTr("Yellow"), keys: ["Tab"],
          app: qsTr("Next area: posters → header → A–Z strip; in a show: episodes ↔ seasons (Left/Right choose the season); Library: list ↔ Scan all (OK scans)"), player: qsTr("mpv integrated: next audio track") },
        { button: qsTr("Blue"), keys: ["F3"],
          app: qsTr("Next sort order (A–Z, Newest, Year, Last played)"), player: qsTr("mpv integrated: next subtitles") },
        { button: qsTr("A spare button"), keys: ["W"],
          app: qsTr("Mark the episode watched / unwatched"), player: "–" },
        { button: qsTr("Home / TV"), keys: ["Ctrl+Shift+F9"],
          app: qsTr("Start MatryoshkaV2 in the Media Center, or bring it to the front"), player: "–" },
        { button: qsTr("Close (a spare button)"), keys: ["Alt+F4"],
          app: qsTr("Close MatryoshkaV2 (Windows closes the window in front)"), player: qsTr("Close the player") }
    ]

    component KeyCap: Rectangle {
        property alias text: capText.text
        implicitWidth: capText.implicitWidth + 2 * Theme.sp2
        implicitHeight: capText.implicitHeight + Theme.sp1 * 2
        radius: Theme.radiusMd
        color: Theme.surfaceContainerHighest
        border.color: Theme.outlineVariant
        Text {
            id: capText
            anchors.centerIn: parent
            font.family: Theme.fontFamilyMono
            font.pixelSize: Theme.monoMd
            color: Theme.fgSurface
        }
    }
    // Column widths, as shares of the page: button, keys, player; the
    // MatryoshkaV2 column takes the rest.
    readonly property real colButton: width * 0.2
    readonly property real colKeys: width * 0.24
    readonly property real colPlayer: width * 0.2

    component Cell: Text {
        Layout.alignment: Qt.AlignTop
        wrapMode: Text.WordWrap
        font.family: Theme.fontFamilyBody
        font.pixelSize: Theme.labelXl
        color: Theme.fgSurface
    }
    component Head: Cell {
        font.pixelSize: Theme.labelLg
        font.weight: Font.Bold
        color: Theme.outline
    }

    Text {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        text: qsTr("With a FLIRC USB receiver, any IR remote works: in the FLIRC program, teach each remote button the key shown here.")
        font.family: Theme.fontFamilyBody
        font.pixelSize: Theme.titleMd
        color: Theme.fgSurfaceVariant
    }

    // Key test: shows which key a remote button really sends (FLIRC profiles,
    // media keys taken by other programs). While it runs it takes every key,
    // also the dialog's shortcuts; Esc or 10 s without a key end it.
    property bool testing: false
    property string lastKey: ""
    function startTest() {
        lastKey = ""
        testing = true
        testBox.forceActiveFocus()
        testIdle.restart()
    }
    function stopTest() {
        testing = false
        testBox.focus = false
    }
    Timer { id: testIdle; interval: 10000; onTriggered: root.stopTest() }

    Rectangle {
        id: testBox
        Layout.fillWidth: true
        implicitHeight: testText.implicitHeight + 2 * Theme.sp3
        radius: Theme.radiusMd
        color: root.testing ? Theme.surfaceContainerHighest : Theme.surfaceContainerHigh
        border.color: root.testing ? Theme.focusRing : Theme.outlineVariant
        border.width: root.testing ? 2 : 1
        Keys.onShortcutOverride: (event) => event.accepted = root.testing
        Keys.onPressed: (event) => {
            if (!root.testing) return
            event.accepted = true
            if (event.key === Qt.Key_Escape) { root.stopTest(); return }
            const name = WindowHelper.keyName(event.key, event.modifiers)
            if (name !== "") root.lastKey = name
            testIdle.restart()
        }
        onActiveFocusChanged: if (!activeFocus && root.testing) root.stopTest()
        Text {
            id: testText
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            anchors.margins: Theme.sp3
            wrapMode: Text.WordWrap
            font.family: Theme.fontFamilyBody
            font.pixelSize: root.testing && root.lastKey !== "" ? Theme.headlineSm : Theme.titleMd
            color: Theme.fgSurface
            text: !root.testing ? qsTr("Key test: press OK (Enter) or click here, then press remote buttons to see which key arrives.")
                : root.lastKey === "" ? qsTr("Press a remote button … (Esc ends the test)")
                : qsTr("Received: %1").arg(root.lastKey)
        }
        MouseArea {
            anchors.fill: parent
            enabled: !root.testing
            cursorShape: Qt.PointingHandCursor
            onClicked: root.startTest()
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: Theme.sp4
        Head { Layout.preferredWidth: root.colButton; text: qsTr("Remote button") }
        Head { Layout.preferredWidth: root.colKeys; text: qsTr("FLIRC key") }
        Head { Layout.fillWidth: true; text: qsTr("MatryoshkaV2") }
        Head { Layout.preferredWidth: root.colPlayer; text: qsTr("Player") }
    }
    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.outlineVariant }

    Repeater {
        model: root.rows
        delegate: RowLayout {
            id: row
            required property var modelData
            Layout.fillWidth: true
            spacing: Theme.sp4
            Cell {
                Layout.preferredWidth: root.colButton
                text: row.modelData.button
                font.weight: Font.DemiBold
            }
            Flow {
                Layout.preferredWidth: root.colKeys
                Layout.alignment: Qt.AlignTop
                spacing: Theme.sp1
                Repeater {
                    model: row.modelData.keys
                    KeyCap { required property string modelData; text: modelData }
                }
            }
            Cell { Layout.fillWidth: true; Layout.preferredWidth: 1; text: row.modelData.app }
            Cell { Layout.preferredWidth: root.colPlayer; text: row.modelData.player; color: Theme.fgSurfaceVariant }
        }
    }

    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.outlineVariant }

    Cell {
        Layout.fillWidth: true
        text: qsTr("Keyboard only: Shift+Tab goes through the areas backwards, the letters A–Z and 0–9 work like the A–Z strip, Home and End jump to the first and last poster, Page Up/Down page through the posters, Esc closes the details or a dialog, F11 switches full screen, F1 opens this dialog.")
              + "\n" + qsTr("Two keys per button: teach the remote button either one. The player reacts to Ctrl+P and Ctrl+Shift+S only if they are assigned there.")
              + "\n" + qsTr("Ctrl+Shift+F9 is the shortcut key of the Start menu entry \"MatryoshkaV2 Media Center\" (created by the installer). Windows starts it from any program; if MatryoshkaV2 is already running, it comes to the front in the Media Center. Without the installer, create a shortcut to MatryoshkaV2.exe with the argument --mediacenter and give it a shortcut key.")
              + "\n" + qsTr("The power button: teach it the power key of the FLIRC program; FLIRC can also wake the computer from sleep (see the FLIRC documentation).")
        color: Theme.fgSurfaceVariant
        lineHeight: 1.2
    }
}
