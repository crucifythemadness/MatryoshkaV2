import QtQuick
import QtQuick.Layouts

// Live scan status: phase, current folder, progress (indeterminate while
// files are still being discovered) and Cancel.
Rectangle {
    id: root

    property ScanController scanner

    readonly property string phaseText: {
        switch (scanner.phase) {
        case 0: return qsTr("Looking for movies… %n file(s) found", "", scanner.done)
        case 1: return qsTr("Reading media info… %1 of %2").arg(scanner.done).arg(scanner.total)
        default: return qsTr("Finishing…")
        }
    }

    implicitHeight: scanner.scanning ? layout.implicitHeight + 2 * Theme.sp3 : 0
    clip: true
    color: Theme.surfaceContainer
    Behavior on implicitHeight { NumberAnimation { duration: Theme.animNormal; easing.type: Easing.OutCubic } }

    ColumnLayout {
        id: layout
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: Theme.sp3
        anchors.leftMargin: Theme.sp4
        anchors.rightMargin: Theme.sp4
        spacing: Theme.sp2

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp3

            Text {
                text: root.phaseText
                font.family: Theme.fontFamilyBody
                font.pixelSize: Theme.labelXl
                font.weight: Font.DemiBold
                color: Theme.fgSurface
            }
            Text {
                Layout.fillWidth: true
                text: root.scanner.currentFolder
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.monoSm
                color: Theme.outline
                elide: Text.ElideMiddle
            }
            Text {
                visible: root.scanner.percent >= 0
                text: root.scanner.percent + " %"
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.monoXl
                font.weight: Font.Bold
                color: Theme.primary
            }
            ThemedButton {
                text: qsTr("Cancel")
                variant: "ghost"
                implicitHeight: Theme.fs(28)
                onClicked: root.scanner.cancel()
            }
        }

        Rectangle {
            id: track
            Layout.fillWidth: true
            height: 4
            radius: 2
            color: Theme.surfaceContainerHighest
            clip: true

            Rectangle { // determinate
                visible: root.scanner.percent >= 0
                width: track.width * Math.max(0, root.scanner.percent) / 100
                height: parent.height
                radius: 2
                color: Theme.primaryContainer
                Behavior on width { NumberAnimation { duration: Theme.animNormal } }
            }
            Rectangle { // indeterminate sweep
                id: sweep
                visible: root.scanner.percent < 0
                width: track.width * 0.25
                height: parent.height
                radius: 2
                color: Theme.secondaryContainer
                NumberAnimation on x {
                    running: sweep.visible && root.scanner.scanning
                    from: -sweep.width
                    to: track.width
                    duration: 1200
                    loops: Animation.Infinite
                }
            }
        }
    }
}
