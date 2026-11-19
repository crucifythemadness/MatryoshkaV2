import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// "Resume at 1:12:05 / Start over" before an mpv playback of a movie that was
// stopped partway. Remote: Left/Right choose, OK confirms, Back cancels
// (nothing plays).
ThemedPopup {
    id: root

    property string fileId
    property string movieTitle
    property real resumeMs: 0
    property string resumeTime
    property int choice: 0   // 0 = resume, 1 = start over

    signal chosen(string fileId, real startMs)

    function ask(id, titleText, offer) {
        fileId = id
        movieTitle = titleText
        resumeMs = offer.resumeMs
        resumeTime = offer.time
        choice = 0
        pendingStartMs = -1
        open()
    }
    // Playback starts once the dialog is fully closed: a popup gives focus back
    // to the item behind it at the end of its exit transition, which would
    // take the keys away from the PlayerView opened meanwhile.
    property real pendingStartMs: -1
    function accept(which) {
        pendingStartMs = which === 0 ? resumeMs : 0
        close()
    }
    onClosed: {
        if (pendingStartMs < 0)
            return
        const start = pendingStartMs
        pendingStartMs = -1
        chosen(fileId, start)
    }

    title: qsTr("Continue watching?")
    width: Math.min(parent ? parent.width - 2 * Theme.sp8 : Theme.fs(520), Theme.fs(520))
    onOpened: keyCatcher.forceActiveFocus()

    Item {
        id: keyCatcher
        width: parent.width
        implicitHeight: column.implicitHeight
        focus: true
        Keys.onPressed: (event) => {
            switch (event.key) {
            case Qt.Key_Left: case Qt.Key_Up: root.choice = 0; break
            case Qt.Key_Right: case Qt.Key_Down: case Qt.Key_Tab: root.choice = 1; break
            case Qt.Key_Return: case Qt.Key_Enter: case Qt.Key_Select: case Qt.Key_Space:
            case Qt.Key_MediaPlay: case Qt.Key_MediaTogglePlayPause: case Qt.Key_Play:
                root.accept(root.choice); break
            case Qt.Key_Backspace: case Qt.Key_Back: case Qt.Key_Escape: case Qt.Key_MediaStop:
                root.close(); break
            default:
                if (WindowHelper.isPlayKey(event.key, event.modifiers)) root.accept(root.choice)
                else return
            }
            event.accepted = true
        }

        ColumnLayout {
            id: column
            width: parent.width
            spacing: Theme.sp5

            Text {
                Layout.fillWidth: true
                text: root.movieTitle
                wrapMode: Text.WordWrap
                font.family: Theme.fontFamilyHeadline
                font.pixelSize: Theme.fs(20)
                font.weight: Font.Bold
                color: Theme.fgSurface
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.sp3
                Repeater {
                    model: [qsTr("Resume at %1").arg(root.resumeTime), qsTr("Start over")]
                    delegate: ThemedButton {
                        required property string modelData
                        required property int index
                        Layout.fillWidth: true
                        implicitHeight: Theme.fs(52)
                        text: modelData
                        iconName: index === 0 ? "play" : "seekback"
                        font.pixelSize: Theme.fs(17)
                        variant: root.choice === index ? "primary" : "secondary"
                        focusPolicy: Qt.NoFocus
                        onHoveredChanged: if (hovered) root.choice = index
                        onClicked: root.accept(index)
                        // Remote focus: the same ring as everywhere in the Media Center.
                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: -Theme.focusRingWidthSm
                            radius: Theme.radiusMd + Theme.focusRingWidthSm
                            color: "transparent"
                            border.width: root.choice === index ? Theme.focusRingWidthSm : 0
                            border.color: Theme.focusRing
                        }
                    }
                }
            }
        }
    }
}
