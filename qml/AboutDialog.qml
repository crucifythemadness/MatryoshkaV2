import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// About MatryoshkaV2: the same facts as Oborcopy's About dialog (version,
// build date, Qt, compiler, system, license), plus the TMDB notice the TMDB
// terms require. "About the developers" switches to the people and tools.
ThemedPopup {
    id: root

    property bool showDevelopers: false

    title: showDevelopers ? qsTr("About the developers") : qsTr("About %1").arg(BuildInfo.name)
    width: Math.min(Theme.fs(600), parent ? parent.width - 2 * Theme.sp8 : Theme.fs(600))
    onAboutToShow: showDevelopers = false

    component Fact: Text {
        font.family: Theme.fontFamilyBody
        font.pixelSize: Theme.titleMd
        color: Theme.fgSurface
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }
    component FactLabel: Text {
        font.family: Theme.fontFamilyBody
        font.pixelSize: Theme.titleMd
        color: Theme.outline
    }
    component Link: RowLayout {
        id: link
        property string url
        spacing: Theme.sp2
        SvgIcon { name: "link"; size: Theme.fs(14); color: Theme.primary }
        Text {
            text: link.url
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.titleMd
            color: linkHover.hovered ? Theme.fgSurface : Theme.primary
            font.underline: linkHover.hovered
            HoverHandler { id: linkHover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: Qt.openUrlExternally(link.url) }
        }
    }
    component DeveloperCard: Rectangle {
        id: card
        property string name
        property string logo
        property var links: []
        Layout.fillWidth: true
        implicitHeight: cardRow.implicitHeight + 2 * Theme.sp4
        radius: Theme.radiusLg
        color: Theme.surfaceContainerHigh
        border.color: Theme.outlineVariant
        RowLayout {
            id: cardRow
            anchors.fill: parent
            anchors.margins: Theme.sp4
            spacing: Theme.sp5
            Image {
                source: card.logo
                Layout.preferredWidth: Theme.fs(80)
                Layout.preferredHeight: Theme.fs(80)
                sourceSize: Qt.size(Theme.fs(80) * 2, Theme.fs(80) * 2)
                fillMode: Image.PreserveAspectFit
                smooth: true
                mipmap: true
            }
            ColumnLayout {
                spacing: Theme.sp2
                Text {
                    text: card.name
                    font.family: Theme.fontFamilyHeadline
                    font.pixelSize: Theme.headlineSm
                    font.weight: Font.Bold
                    color: Theme.fgSurface
                }
                Repeater {
                    model: card.links
                    delegate: Link { required property string modelData; url: modelData }
                }
            }
            // A nested layout cannot grow beyond its content; without this the
            // spare width is shared out and the text moves right.
            Item { Layout.fillWidth: true }
        }
    }

    ColumnLayout {
        width: parent.width
        spacing: Theme.sp5

        // ── About MatryoshkaV2 ───────────────────────────────────────────
        RowLayout {
            visible: !root.showDevelopers
            Layout.fillWidth: true
            spacing: Theme.sp6

            Image {
                Layout.alignment: Qt.AlignTop
                source: "qrc:/qt/qml/MatryoshkaV2/resources/icons/matryoshka.svg"
                Layout.preferredWidth: Theme.fs(96)
                Layout.preferredHeight: Theme.fs(96)
                sourceSize: Qt.size(Theme.fs(96) * 2, Theme.fs(96) * 2)
                smooth: true
                mipmap: true
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: Theme.sp2
                Text {
                    text: BuildInfo.name
                    font.family: Theme.fontFamilyHeadline
                    font.pixelSize: Theme.headlineLg
                    font.weight: Font.ExtraBold
                    color: Theme.fgSurface
                }
                Text {
                    Layout.fillWidth: true
                    text: BuildInfo.tagline
                    wrapMode: Text.WordWrap
                    font.family: Theme.fontFamilyBody
                    font.pixelSize: Theme.titleMd
                    color: Theme.fgSurfaceVariant
                }
                GridLayout {
                    Layout.topMargin: Theme.sp3
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: Theme.sp5
                    rowSpacing: Theme.sp2
                    FactLabel { text: qsTr("Version:") }
                    Fact { text: BuildInfo.version; font.weight: Font.Bold }
                    FactLabel { text: qsTr("Build date:") }
                    Fact { text: BuildInfo.buildDate }
                    FactLabel { text: qsTr("Qt version:") }
                    Fact { text: BuildInfo.qtVersion }
                    FactLabel { text: qsTr("Compiler:") }
                    Fact { text: BuildInfo.compiler }
                    FactLabel { text: qsTr("System:") }
                    Fact { text: BuildInfo.platform }
                    FactLabel { text: qsTr("License:") }
                    Fact { text: BuildInfo.license }
                }
                Text {
                    Layout.topMargin: Theme.sp3
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("Successor of Matryoshka (.NET). Built with C++ and Qt Quick. Media information by MediaInfo, playback by MPC-HC or mpv.")
                    font.family: Theme.fontFamilyBody
                    font.pixelSize: Theme.labelLg
                    color: Theme.outline
                }
            }
        }
        TmdbAttribution {
            visible: !root.showDevelopers
            Layout.fillWidth: true
        }

        // ── About the developers ─────────────────────────────────────────
        Text {
            visible: root.showDevelopers
            text: qsTr("The people and tools behind %1").arg(BuildInfo.name)
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.titleMd
            color: Theme.fgSurfaceVariant
        }
        DeveloperCard {
            visible: root.showDevelopers
            name: "Claude"
            logo: "qrc:/qt/qml/MatryoshkaV2/resources/logos/claude_logo.png"
            links: ["https://claude.ai/"]
        }
        DeveloperCard {
            visible: root.showDevelopers
            name: "CrucifyTheMadness"
            logo: "qrc:/qt/qml/MatryoshkaV2/resources/logos/crucifythemadness_logo.png"
            links: ["https://github.com/crucifythemadness", "https://m.twitch.tv/crucifythemadness/home",
                    "https://bandcamp.com/crucifythemadness"]
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp2
            ThemedButton {
                text: root.showDevelopers ? qsTr("Back") : qsTr("About the developers")
                variant: "secondary"
                onClicked: root.showDevelopers = !root.showDevelopers
            }
            Item { Layout.fillWidth: true }
            ThemedButton {
                text: qsTr("Close")
                variant: "primary"
                onClicked: root.close()
            }
        }
    }
}
