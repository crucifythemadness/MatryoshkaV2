import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// About MatryoshkaV2: the same facts as Oborcopy's About dialog (version,
// build date, Qt, compiler, system, license), plus the TMDB notice the TMDB
// terms require. "About the developers" switches to the people and tools,
// "About Qt" to the facts of Qt's own About Qt box (QMessageBox::aboutQt is a
// Widgets dialog; this app is QML only). "Remote control" lists the keys for
// an IR remote with a FLIRC receiver (RemoteKeysPage).
ThemedPopup {
    id: root

    property string page: "about"   // "about" | "developers" | "qt" | "remote"
    property string startPage: "about"

    // Opens on a given page; a plain open() always starts on "about".
    function openPage(name) { startPage = name; open() }

    title: page === "developers" ? qsTr("About the developers")
         : page === "qt" ? qsTr("About Qt")
         : page === "remote" ? qsTr("Remote control & keys")
         : qsTr("About %1").arg(BuildInfo.name)
    // The key table needs four columns, so that page is wider.
    readonly property int preferredWidth: Theme.fs(page === "remote" ? 980 : 600)
    width: Math.min(preferredWidth, parent ? parent.width - 2 * Theme.sp8 : preferredWidth)
    onAboutToShow: page = startPage
    onClosed: startPage = "about"

    // Remote control: Back returns to the first page, arrows and Page Up/Down
    // scroll the long pages (Esc closes, as in every dialog).
    // `pages` scrolls by 90 % of the visible height, `px` by pixels.
    function scrollBy(px, pages) {
        const f = page === "remote" ? remotePage : page === "qt" ? qtPage : null
        if (!f) return
        const dy = px + pages * f.height * 0.9
        f.contentY = Math.max(0, Math.min(f.contentHeight - f.height, f.contentY + dy))
    }
    Shortcut { enabled: root.opened && root.page !== "about"; sequences: ["Backspace", "Back"]; onActivated: root.page = "about" }
    Shortcut { enabled: root.opened; sequence: "Down"; onActivated: root.scrollBy(Theme.fs(60), 0) }
    Shortcut { enabled: root.opened; sequence: "Up"; onActivated: root.scrollBy(-Theme.fs(60), 0) }
    Shortcut { enabled: root.opened; sequence: "PgDown"; onActivated: root.scrollBy(0, 1) }
    Shortcut { enabled: root.opened; sequence: "PgUp"; onActivated: root.scrollBy(0, -1) }
    // OK on the remote page starts the key test at its top.
    Shortcut {
        enabled: root.opened && root.page === "remote" && !remoteKeys.testing
        sequences: ["Return", "Enter", "Select"]
        onActivated: { remotePage.contentY = 0; remoteKeys.startTest() }
    }
    onPageChanged: if (remoteKeys.testing) remoteKeys.stopTest()

    component Fact: Text {
        font.family: Theme.fontFamilyBody
        font.pixelSize: Theme.titleMd
        color: Theme.fgSurface
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }
    // A paragraph of the About Qt text; <a href> links open in the browser.
    component Paragraph: Text {
        font.family: Theme.fontFamilyBody
        font.pixelSize: Theme.labelXl
        color: Theme.fgSurface
        linkColor: Theme.primary
        wrapMode: Text.WordWrap
        textFormat: Text.StyledText
        Layout.fillWidth: true
        onLinkActivated: (url) => Qt.openUrlExternally(url)
        HoverHandler { cursorShape: parent.hoveredLink ? Qt.PointingHandCursor : Qt.ArrowCursor }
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
            color: linkArea.containsMouse ? Theme.fgSurface : Theme.primary
            font.underline: linkArea.containsMouse
            // MouseArea, not TapHandler: the click must not reach the Library behind.
            MouseArea {
                id: linkArea
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: Qt.openUrlExternally(link.url)
            }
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
            visible: root.page === "about"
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
                    text: qsTr("Successor of Matryoshka (.NET). Built with C++ and Qt Quick. Media information by MediaInfo, playback by MPC-HC or mpv (also built in through libmpv).")
                    font.family: Theme.fontFamilyBody
                    font.pixelSize: Theme.labelLg
                    color: Theme.outline
                }
            }
        }
        TmdbAttribution {
            visible: root.page === "about"
            Layout.fillWidth: true
        }

        // ── About the developers ─────────────────────────────────────────
        Text {
            visible: root.page === "developers"
            text: qsTr("The people and tools behind %1").arg(BuildInfo.name)
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.titleMd
            color: Theme.fgSurfaceVariant
        }
        DeveloperCard {
            visible: root.page === "developers"
            name: "Claude"
            logo: "qrc:/qt/qml/MatryoshkaV2/resources/logos/claude_logo.png"
            links: ["https://claude.ai/"]
        }
        DeveloperCard {
            visible: root.page === "developers"
            name: "CrucifyTheMadness"
            logo: "qrc:/qt/qml/MatryoshkaV2/resources/logos/crucifythemadness_logo.png"
            links: ["https://github.com/crucifythemadness", "https://m.twitch.tv/crucifythemadness/home",
                    "https://bandcamp.com/crucifythemadness"]
        }

        // ── About Qt ─────────────────────────────────────────────────────
        // Longer than the other pages: it scrolls when the window is low.
        Flickable {
            id: qtPage
            visible: root.page === "qt"
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, root.parent ? root.parent.height - Theme.fs(220) : contentHeight)
            contentHeight: qtRow.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            RowLayout {
                id: qtRow
                width: qtPage.width - Theme.sp3
                spacing: Theme.sp6

                Image {
                    Layout.alignment: Qt.AlignTop
                    source: "qrc:/qt/qml/MatryoshkaV2/resources/logos/qt_logo.svg"
                    Layout.preferredWidth: Theme.fs(96)
                    Layout.preferredHeight: Theme.fs(96) * 339 / 462   // the logo's aspect ratio
                    sourceSize: Qt.size(Theme.fs(96) * 2, Theme.fs(96) * 2 * 339 / 462)
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                    mipmap: true
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: Theme.sp3
                    Text {
                        text: qsTr("About Qt")
                        font.family: Theme.fontFamilyHeadline
                        font.pixelSize: Theme.headlineSm
                        font.weight: Font.Bold
                        color: Theme.fgSurface
                    }
                    Paragraph { text: qsTr("This program uses Qt version %1.").arg(BuildInfo.qtRuntimeVersion) }
                    Paragraph { text: qsTr("Qt is a C++ toolkit for cross-platform application development.") }
                    Paragraph { text: qsTr("Qt provides single-source portability across all major desktop operating systems. It is also available for embedded Linux and other embedded and mobile operating systems.") }
                    Paragraph { text: qsTr("Qt is available under multiple licensing options designed to accommodate the needs of our various users.") }
                    Paragraph { text: qsTr("Qt licensed under our commercial license agreement is appropriate for development of proprietary/commercial software where you do not want to share any source code with third parties or otherwise cannot comply with the terms of GNU (L)GPL.") }
                    Paragraph { text: qsTr("Qt licensed under GNU (L)GPL is appropriate for the development of Qt applications provided you can comply with the terms and conditions of the respective licenses.") }
                    Paragraph { text: qsTr("Please see <a href=\"https://www.qt.io/licensing/\">qt.io/licensing</a> for an overview of Qt licensing.") }
                    Paragraph { text: qsTr("Copyright (C) The Qt Company Ltd. and other contributors.") }
                    Paragraph { text: qsTr("Qt and the Qt logo are trademarks of The Qt Company Ltd.") }
                    Paragraph { text: qsTr("Qt is The Qt Company Ltd. product developed as an open source project. See <a href=\"https://www.qt.io/\">qt.io</a> for more information.") }
                }
            }
        }

        // ── Remote control & keys ────────────────────────────────────────
        Flickable {
            id: remotePage
            visible: root.page === "remote"
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, root.parent ? root.parent.height - Theme.fs(220) : contentHeight)
            contentHeight: remoteKeys.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            RemoteKeysPage {
                id: remoteKeys
                width: remotePage.width - Theme.sp4
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp2
            ThemedButton {
                visible: root.page === "about"
                text: qsTr("Remote control")
                variant: "secondary"
                onClicked: root.page = "remote"
            }
            ThemedButton {
                visible: root.page === "about"
                text: qsTr("About the developers")
                variant: "secondary"
                onClicked: root.page = "developers"
            }
            ThemedButton {
                visible: root.page === "about"
                text: qsTr("About Qt")
                variant: "secondary"
                onClicked: root.page = "qt"
            }
            ThemedButton {
                visible: root.page !== "about"
                text: qsTr("Back")
                variant: "secondary"
                onClicked: root.page = "about"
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
