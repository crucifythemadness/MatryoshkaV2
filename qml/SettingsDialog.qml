import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Settings: section list on the left, page on the right. Every change is
// saved immediately (AppConfig persists on each setter).
ThemedPopup {
    id: root

    property AppConfig appConfig
    property PlayerController player
    property TmdbController tmdb
    property BackupRestoreController backup
    property string screenName
    property int currentPage: 0

    readonly property var pages: [
        { label: qsTr("General"), icon: "settings", ready: true },
        { label: qsTr("Scan & MediaInfo"), icon: "refresh", ready: true },
        { label: qsTr("Player"), icon: "mediacenter", ready: true },
        { label: qsTr("Audio & Video"), icon: "audio", ready: true },
        { label: qsTr("TMDB"), icon: "search", ready: true },
        { label: qsTr("Backup & Restore"), icon: "backup", ready: true },
    ]

    title: qsTr("Settings")
    width: Math.min(Theme.fs(760), parent ? parent.width - 2 * Theme.sp8 : Theme.fs(760))
    height: Math.min(Theme.fs(540), parent ? parent.height - 2 * Theme.sp8 : Theme.fs(540))

    RowLayout {
        anchors.fill: parent
        spacing: Theme.sp5

        Column {
            Layout.alignment: Qt.AlignTop
            Layout.preferredWidth: Theme.fs(190)
            spacing: Theme.sp1

            Repeater {
                model: root.pages
                delegate: AbstractButton {
                    id: navItem
                    required property var modelData
                    required property int index
                    readonly property bool active: root.currentPage === index

                    width: parent.width
                    height: Theme.controlHeight
                    enabled: modelData.ready
                    hoverEnabled: true
                    onClicked: root.currentPage = index

                    background: Rectangle {
                        radius: Theme.radiusMd
                        color: navItem.active ? Theme.p20 : navItem.hovered ? Theme.p05 : "transparent"
                    }
                    contentItem: RowLayout {
                        spacing: Theme.sp2
                        SvgIcon {
                            Layout.leftMargin: Theme.sp2
                            name: navItem.modelData.icon
                            size: Theme.fs(16)
                            color: navItem.active ? Theme.primary : Theme.fgSurfaceVariant
                            opacity: navItem.enabled ? 1 : 0.4
                        }
                        Text {
                            Layout.fillWidth: true
                            text: navItem.modelData.label
                            font.family: Theme.fontFamilyBody
                            font.pixelSize: Theme.labelXl
                            font.weight: navItem.active ? Font.DemiBold : Font.Normal
                            color: navItem.active ? Theme.primary : Theme.fgSurface
                            opacity: navItem.enabled ? 1 : 0.4
                            elide: Text.ElideRight
                        }
                        Text {
                            visible: !navItem.modelData.ready
                            Layout.rightMargin: Theme.sp2
                            text: qsTr("soon")
                            font.family: Theme.fontFamilyMono
                            font.pixelSize: Theme.monoSm
                            color: Theme.outline
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            color: Theme.outlineVariant
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: root.currentPage

            GeneralSettingsPage { appConfig: root.appConfig; backup: root.backup }
            ScanSettingsPage { appConfig: root.appConfig }
            PlayerSettingsPage { appConfig: root.appConfig; player: root.player; backup: root.backup; screenName: root.screenName }
            AudioVideoSettingsPage { appConfig: root.appConfig; player: root.player }
            TmdbSettingsPage { appConfig: root.appConfig; tmdb: root.tmdb }
            BackupSettingsPage { controller: root.backup }
        }
    }

    component GeneralSettingsPage: Flickable {
        id: page
        property AppConfig appConfig
        property BackupRestoreController backup

        contentHeight: pageColumn.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

        ConfirmDialog {
            id: resetDialog
            title: qsTr("Reset all settings")
            message: qsTr("Set all options back to their defaults?\n\nYour scan folders, library and covers stay. The window position, panel sizes and your TMDB key are kept as well.")
            confirmText: qsTr("Reset")
            onConfirmed: page.appConfig.resetOptions()
        }

        ColumnLayout {
            id: pageColumn
            width: page.width
            spacing: Theme.sp3

            SectionLabel { text: qsTr("Display") }
            ThemedSwitch {
                Layout.fillWidth: true
                text: qsTr("Start MatryoshkaV2 in full screen (needs at least 1920×1080)")
                checked: page.appConfig.startFullscreen
                onToggled: page.appConfig.setStartFullscreen(checked)
            }
            ThemedSwitch {
                Layout.fillWidth: true
                text: qsTr("Keep the taskbar visible in full screen")
                checked: page.appConfig.fullscreenKeepTaskbar
                onToggled: page.appConfig.setFullscreenKeepTaskbar(checked)
            }
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("Off: full screen covers the whole display, including the taskbar, while MatryoshkaV2 is active.")
                font.family: Theme.fontFamilyBody
                font.pixelSize: Theme.labelLg
                color: Theme.outline
            }

            SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Start in") }
            ThemedRadio {
                text: qsTr("Library mode (manage folders, search with keyboard and mouse)")
                checked: page.appConfig.startMode === "library"
                onToggled: if (checked) page.appConfig.setStartMode("library")
            }
            ThemedRadio {
                text: qsTr("Media Center mode (sofa, mouse only)")
                checked: page.appConfig.startMode === "mediacenter"
                onToggled: if (checked) page.appConfig.setStartMode("mediacenter")
            }

            SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Font size") }
            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.sp3
                Text {
                    text: "A"
                    font.family: Theme.fontFamilyHeadline
                    font.pixelSize: 12
                    color: Theme.fgSurfaceVariant
                }
                ThemedSlider {
                    Layout.fillWidth: true
                    from: 0.8
                    to: 1.6
                    stepSize: 0.05
                    snapMode: Slider.SnapAlways
                    value: page.appConfig.fontScale
                    onMoved: page.appConfig.setFontScale(value)
                }
                Text {
                    text: "A"
                    font.family: Theme.fontFamilyHeadline
                    font.pixelSize: 22
                    color: Theme.fgSurfaceVariant
                }
                Text {
                    Layout.preferredWidth: Theme.fs(48)
                    horizontalAlignment: Text.AlignRight
                    text: Math.round(page.appConfig.fontScale * 100) + " %"
                    font.family: Theme.fontFamilyMono
                    font.pixelSize: Theme.monoLg
                    color: Theme.primary
                }
                ThemedButton {
                    text: qsTr("Reset")
                    variant: "ghost"
                    enabled: Math.abs(page.appConfig.fontScale - 1.0) > 0.001
                    onClicked: page.appConfig.setFontScale(1.0)
                }
            }
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("Scales all text in MatryoshkaV2. Windows/Linux display scaling is applied in addition.")
                font.family: Theme.fontFamilyBody
                font.pixelSize: Theme.labelLg
                color: Theme.outline
            }

            SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Data folder") }
            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.sp3
                Text {
                    Layout.fillWidth: true
                    text: page.backup ? page.backup.dataDir : ""
                    elide: Text.ElideMiddle
                    font.family: Theme.fontFamilyMono
                    font.pixelSize: Theme.monoLg
                    color: Theme.fgSurface
                }
                ThemedButton {
                    text: qsTr("Open folder")
                    iconName: "folder"
                    onClicked: page.backup.openDataFolder()
                }
            }
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("Settings, scan folders, library, covers and TMDB data are kept here. Use Backup & Restore to copy them.")
                font.family: Theme.fontFamilyBody
                font.pixelSize: Theme.labelLg
                color: Theme.outline
            }

            SectionLabel { Layout.topMargin: Theme.sp4; text: qsTr("Reset") }
            ThemedButton {
                text: qsTr("Reset all settings…")
                onClicked: resetDialog.open()
            }
        }
    }
}
