import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// One scan folder: drive icon, status dot, drive name, path, free space.
Rectangle {
    id: root

    required property int index
    required property string volumeId
    required property string volumeName
    required property string volumeLabel
    required property string userName
    required property string kind
    required property string path
    required property bool online
    required property bool volumeOnline
    required property real freeBytes
    required property real totalBytes
    required property string relativePath
    required property string hostName       // network share: the machine behind it

    // { count, bytes } of the library files in this folder (from LibraryModel).
    property var stats: ({ count: 0, bytes: 0 })
    property bool scanning: false

    signal renameRequested()
    signal removeRequested()
    signal rescanRequested()
    signal remapRequested()
    signal wakeRequested()

    readonly property string statusText: {
        if (online)
            return totalBytes > 0 ? qsTr("%1 free of %2").arg(Theme.formatBytes(freeBytes)).arg(Theme.formatBytes(totalBytes))
                                  : qsTr("Online")
        if (volumeOnline)
            return qsTr("Folder not found on the drive")
        return totalBytes > 0 ? qsTr("Offline · %1 free of %2 (last known)").arg(Theme.formatBytes(freeBytes)).arg(Theme.formatBytes(totalBytes))
                              : qsTr("Offline")
    }

    implicitHeight: content.implicitHeight + 2 * Theme.sp3
    radius: Theme.radiusLg
    color: hover.hovered ? Theme.surfaceContainerHigh : Theme.surfaceContainer
    Behavior on color { ColorAnimation { duration: Theme.animFast } }

    HoverHandler { id: hover }

    RowLayout {
        id: content
        anchors.fill: parent
        anchors.margins: Theme.sp3
        spacing: Theme.sp3

        SvgIcon {
            Layout.alignment: Qt.AlignTop
            name: root.kind === "network" ? "network" : root.kind === "removable" ? "usb" : "drive"
            size: Theme.fs(22)
            color: root.online ? Theme.primary : Theme.outline
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: Theme.sp1

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.sp1
                StatusDot { online: root.online }
                Text {
                    Layout.fillWidth: true
                    text: root.volumeName
                    font.family: Theme.fontFamilyHeadline
                    font.pixelSize: Theme.titleMd
                    font.weight: Font.Bold
                    color: Theme.fgSurface
                    elide: Text.ElideRight
                }
            }
            Text {
                Layout.fillWidth: true
                text: root.path
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.monoMd
                color: Theme.fgSurfaceVariant
                elide: Text.ElideMiddle
            }
            Text {
                Layout.fillWidth: true
                text: root.statusText
                font.family: Theme.fontFamilyBody
                font.pixelSize: Theme.labelLg
                color: root.online ? Theme.outline : Theme.offline
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                text: root.stats.count > 0
                      ? [root.stats.movies > 0 ? qsTr("%n movie(s)", "", root.stats.movies) : "",
                         root.stats.episodes > 0 ? qsTr("%n episode(s)", "", root.stats.episodes) : "",
                         Theme.formatBytes(root.stats.bytes)].filter(s => s).join(" · ")
                      : qsTr("Not scanned yet")
                font.family: Theme.fontFamilyBody
                font.pixelSize: Theme.labelLg
                font.weight: Font.DemiBold
                color: root.stats.count > 0 ? Theme.primary : Theme.outline
            }
            SpaceBar {
                Layout.fillWidth: true
                Layout.topMargin: Theme.sp1
                opacity: root.online ? 1 : 0.35
                totalBytes: root.totalBytes
                freeBytes: root.freeBytes
            }
        }

        Grid {
            Layout.alignment: Qt.AlignTop
            columns: 2
            opacity: hover.hovered ? 1 : 0
            Behavior on opacity { NumberAnimation { duration: Theme.animFast } }
            IconButton {
                iconName: "refresh"
                tooltip: qsTr("Rescan this folder")
                buttonSize: Theme.fs(28)
                enabled: root.online && !root.scanning
                onClicked: root.rescanRequested()
            }
            IconButton { // also offline: the typical case is a drive reached differently here
                iconName: "link"
                tooltip: qsTr("Re-map… – the folder moved or is reached differently here (e.g. as a network share)")
                buttonSize: Theme.fs(28)
                enabled: !root.scanning   // a running scan would write the old paths back
                onClicked: root.remapRequested()
            }
            IconButton {
                iconName: "edit"
                tooltip: qsTr("Rename drive")
                buttonSize: Theme.fs(28)
                onClicked: root.renameRequested()
            }
            IconButton { // only for a sleeping network share
                visible: root.hostName.length > 0 && !root.volumeOnline
                iconName: "power"
                tooltip: qsTr("Wake %1 (Wake-on-LAN)").arg(root.hostName)
                buttonSize: Theme.fs(28)
                onClicked: root.wakeRequested()
            }
            IconButton {
                iconName: "trash"
                tooltip: qsTr("Remove folder")
                buttonSize: Theme.fs(28)
                danger: true
                onClicked: root.removeRequested()
            }
        }
    }

    ToolTip {
        visible: hover.hovered && !root.online
        delay: 800
        text: qsTr("Drive ID: %1").arg(root.volumeId) + "\n"
              + qsTr("Reached differently on this computer (e.g. as a network share)? Use \"Re-map…\".")
    }
}
