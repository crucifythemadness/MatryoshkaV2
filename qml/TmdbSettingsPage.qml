import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Settings > TMDB (config section "tmdb"). Includes the attribution TMDB
// requires: logo + "uses the TMDB API but is not endorsed or certified by TMDB".
Flickable {
    id: page

    property AppConfig appConfig
    property TmdbController tmdb
    property string keyStatus
    property bool keyOk: false

    function value(key) {
        return appConfig.revision >= 0 ? appConfig.sectionValue("tmdb", key) : undefined
    }
    function set(key, v) { appConfig.setSectionValue("tmdb", key, v) }

    contentHeight: column.implicitHeight
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

    Connections {
        target: page.tmdb
        function onKeyVerified(ok, message) { page.keyOk = ok; page.keyStatus = message }
    }

    component Hint: Text {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        font.family: Theme.fontFamilyBody
        font.pixelSize: Theme.labelLg
        color: Theme.outline
    }
    component OptionSwitch: ThemedSwitch {
        property string key
        Layout.fillWidth: true
        checked: page.value(key) === true
        onToggled: page.set(key, checked)
    }
    component Choice: FilterChip {
        property string key
        property string choice
        checked: page.value(key) === choice
        onClicked: { page.set(key, choice); checked = Qt.binding(() => page.value(key) === choice) }
    }
    component LanguageField: ThemedTextField {
        property string key
        Layout.preferredWidth: Theme.fs(110)
        text: page.value(key) || ""
        onEditingFinished: page.set(key, text.trim())
    }

    ColumnLayout {
        id: column
        width: page.width - Theme.sp3
        spacing: Theme.sp3

        TmdbAttribution { Layout.fillWidth: true }

        OptionSwitch { key: "enabled"; text: qsTr("Load posters, plot and cast from TMDB") }

        SectionLabel { Layout.topMargin: Theme.sp3; text: qsTr("API key") }
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp2
            ThemedTextField {
                id: keyField
                Layout.fillWidth: true
                echoMode: showKey.checked ? TextInput.Normal : TextInput.Password
                placeholderText: qsTr("API key (v3) or API read access token (v4)")
                text: page.value("apiKey") || ""
                onEditingFinished: page.set("apiKey", text.trim())
            }
            FilterChip { id: showKey; text: qsTr("Show") }
            ThemedButton {
                text: qsTr("Test key")
                onClicked: { page.set("apiKey", keyField.text.trim()); page.keyStatus = qsTr("Testing…"); page.tmdb.verifyKey() }
            }
        }
        Text {
            visible: page.keyStatus.length > 0
            text: page.keyStatus
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.labelXl
            color: page.keyOk ? Theme.online : Theme.offline
        }
        Hint {
            text: qsTr("A personal key is free for non-commercial use: themoviedb.org › Settings › API.")
        }
        ThemedButton {
            variant: "ghost"
            text: qsTr("Open TMDB API settings ↗")
            onClicked: Qt.openUrlExternally("https://www.themoviedb.org/settings/api")
        }

        SectionLabel { Layout.topMargin: Theme.sp3; text: qsTr("Language") }
        RowLayout {
            spacing: Theme.sp3
            Text { text: qsTr("Preferred"); color: Theme.fgSurface; font.pixelSize: Theme.labelXl }
            LanguageField { key: "language" }
            Text { text: qsTr("Fallback"); color: Theme.fgSurface; font.pixelSize: Theme.labelXl }
            LanguageField { key: "fallbackLanguage" }
            Text { text: qsTr("Region"); color: Theme.fgSurface; font.pixelSize: Theme.labelXl }
            ThemedTextField {
                Layout.preferredWidth: Theme.fs(60)
                text: page.value("region") || ""
                onEditingFinished: page.set("region", text.trim().toUpperCase())
            }
        }
        Flow {
            Layout.fillWidth: true
            spacing: Theme.sp2
            Repeater {
                model: ["de-DE", "de-CH", "en-US", "fr-FR", "it-IT", "es-ES"]
                Choice { required property string modelData; key: "language"; choice: modelData; text: modelData }
            }
        }
        Hint {
            text: qsTr("Titles and plots use the preferred language; missing texts come from the fallback language. Posters are chosen in the same order, then without text.")
        }

        SectionLabel { Layout.topMargin: Theme.sp3; text: qsTr("Images") }
        Flow {
            Layout.fillWidth: true
            spacing: Theme.sp2
            Choice { key: "posterSize"; choice: "w342"; text: qsTr("Posters small (342 px)") }
            Choice { key: "posterSize"; choice: "w500"; text: qsTr("Medium (500 px)") }
            Choice { key: "posterSize"; choice: "w780"; text: qsTr("Large (780 px)") }
            Choice { key: "posterSize"; choice: "original"; text: qsTr("Original") }
        }
        OptionSwitch { key: "backdrops"; text: qsTr("Download backdrop images (Media Center background)") }
        OptionSwitch { key: "cast"; text: qsTr("Load director and cast") }

        SectionLabel { Layout.topMargin: Theme.sp3; text: qsTr("Matching") }
        OptionSwitch { key: "autoMatch"; text: qsTr("Match new movies automatically after each scan") }
        Flow {
            Layout.fillWidth: true
            spacing: Theme.sp2
            ThemedButton { text: qsTr("Match new movies now"); enabled: page.tmdb.usable; onClicked: page.tmdb.matchMissing() }
            ThemedButton { text: qsTr("Match all again"); enabled: page.tmdb.usable; onClicked: page.tmdb.matchAllAgain() }
            ThemedButton { text: qsTr("Refresh data and posters"); enabled: page.tmdb.usable; onClicked: page.tmdb.refreshAll() }
        }
        Hint {
            text: qsTr("TMDB's terms allow cached data for at most six months: MatryoshkaV2 refreshes entries after five months automatically and hides anything older than six months. Manually fixed matches are never changed by automatic matching.")
        }
    }
}
