pragma Singleton
import QtQuick

// Design-token store for the "Technical Monolith" dark theme (shared with
// Topaz). Every color, font and spacing value of the app lives here; all QML
// files in the MatryoshkaV2 module use it as `Theme.<property>`.
//
// Font sizes are multiplied by `fontScale` (Settings > General > Font size,
// persisted in config.json). OS display scaling is applied by Qt on top.
QtObject {
    id: theme

    // Set from AppConfig in Main.qml.
    property real fontScale: 1.0
    function fs(px) { return Math.round(px * theme.fontScale) }

    // ── Surface hierarchy ────────────────────────────────────────────────
    // Use background shifts instead of borders to separate regions.
    readonly property color surface:                 "#131313"
    readonly property color surfaceContainerLowest:  "#0E0E0E"
    readonly property color surfaceContainerLow:     "#1C1B1B"
    readonly property color surfaceContainer:        "#201F1F"
    readonly property color surfaceContainerHigh:    "#2A2A2A"
    readonly property color surfaceContainerHighest: "#353534"
    readonly property color surfaceBright:           "#393939"

    // ── Brand palette ────────────────────────────────────────────────────
    readonly property color primary:               "#D0BCFF"
    readonly property color primaryContainer:      "#A078FF"
    readonly property color fgPrimary:             "#3C0091"
    readonly property color fgPrimaryContainer:    "#340080"
    readonly property color fgPrimaryFixedVariant: "#5516BE"

    readonly property color secondary:             "#44E2CD"
    readonly property color secondaryContainer:    "#03C6B2"
    readonly property color fgSecondary:           "#003731"
    readonly property color fgSecondaryContainer:  "#004D44"

    readonly property color tertiary:              "#FFB869"
    readonly property color fgTertiary:            "#482900"
    readonly property color fgTertiaryFixedVariant:"#673D00"

    // ── Surface on-colors ────────────────────────────────────────────────
    readonly property color fgSurface:        "#E5E2E1"
    readonly property color fgSurfaceVariant: "#CBC3D7"

    // ── Stroke ───────────────────────────────────────────────────────────
    readonly property color outline:        "#958EA0"
    readonly property color outlineVariant: "#494454"

    // ── Error / status ───────────────────────────────────────────────────
    readonly property color error:          "#FFB4AB"
    readonly property color errorContainer: "#93000A"
    readonly property color online:         "#3DDC84"
    readonly property color offline:        "#FF5A5F"

    // ── Pre-computed alpha variants ──────────────────────────────────────
    readonly property color ov10: Qt.rgba(0x49/255, 0x44/255, 0x54/255, 0.10)
    readonly property color ov20: Qt.rgba(0x49/255, 0x44/255, 0x54/255, 0.20)
    readonly property color ov30: Qt.rgba(0x49/255, 0x44/255, 0x54/255, 0.30)
    readonly property color p05:  Qt.rgba(0xD0/255, 0xBC/255, 0xFF/255, 0.05)
    readonly property color p10:  Qt.rgba(0xD0/255, 0xBC/255, 0xFF/255, 0.10)
    readonly property color p20:  Qt.rgba(0xD0/255, 0xBC/255, 0xFF/255, 0.20)
    readonly property color s05:  Qt.rgba(0x44/255, 0xE2/255, 0xCD/255, 0.05)
    readonly property color s10:  Qt.rgba(0x44/255, 0xE2/255, 0xCD/255, 0.10)
    readonly property color s20:  Qt.rgba(0x44/255, 0xE2/255, 0xCD/255, 0.20)
    readonly property color scrim: Qt.rgba(0, 0, 0, 0.55)

    // ── Typography families (bundled, see main.cpp) ──────────────────────
    readonly property string fontFamilyHeadline: "Manrope"
    readonly property string fontFamilyBody:     "Inter"
    readonly property string fontFamilyMono:     "JetBrains Mono"

    // ── Font sizes (px, scaled) ──────────────────────────────────────────
    readonly property int displayLg:   fs(32)
    readonly property int headlineLg:  fs(24)
    readonly property int headlineMd:  fs(20)
    readonly property int headlineSm:  fs(18)
    readonly property int titleMd:     fs(14)
    readonly property int labelXl:     fs(13)   // radio/switch option labels
    readonly property int labelLg:     fs(12)
    readonly property int labelMd:     fs(11)
    readonly property int labelSm:     fs(10)
    readonly property int labelXs:     fs(9)
    readonly property int monoSm:      fs(10)
    readonly property int monoMd:      fs(11)
    readonly property int monoLg:      fs(12)
    readonly property int monoXl:      fs(13)
    readonly property int monoXxl:     fs(14)
    readonly property int monoDisplay: fs(18)

    // ── Letter spacing (px) ──────────────────────────────────────────────
    readonly property real lsWide:   1.5
    readonly property real lsWidest: 3.0
    readonly property real lsTight: -0.5

    // ── Spacing (px) ─────────────────────────────────────────────────────
    readonly property int sp1:  4
    readonly property int sp2:  8
    readonly property int sp3: 12
    readonly property int sp4: 16
    readonly property int sp5: 20
    readonly property int sp6: 24
    readonly property int sp8: 32

    // ── Corner radii (px) ────────────────────────────────────────────────
    readonly property int radiusSm:   2
    readonly property int radiusMd:   4
    readonly property int radiusLg:  12
    readonly property int radiusFull: 9999

    // ── Sizes ────────────────────────────────────────────────────────────
    readonly property int topBarHeight: fs(56)
    readonly property int controlHeight: fs(34)
    readonly property int iconSize: fs(18)

    // ── Keyboard / remote focus (Media Center) ───────────────────────────
    // Light ring on the purple Play/Continue buttons; poster cards reuse their
    // primary hover outline, lifted like on hover.
    readonly property color focusRing: fgSurface
    readonly property int focusRingWidth: fs(4)
    // Header chips, Movies/Series and the A-Z strip (remote: TV-style areas).
    readonly property int focusRingWidthSm: fs(3)

    // ── Animation ────────────────────────────────────────────────────────
    readonly property int animFast: 120
    readonly property int animNormal: 200

    // ── Helpers ──────────────────────────────────────────────────────────
    function icon(name) {
        return "qrc:/qt/qml/MatryoshkaV2/resources/icons/" + name + ".svg"
    }

    // 6904128 -> "1:55 h"; under an hour "47 min".
    function formatDuration(ms) {
        if (!ms || ms <= 0) return "–"
        const totalMin = Math.round(ms / 60000)
        if (totalMin < 60) return totalMin + " min"
        const m = totalMin % 60
        return Math.floor(totalMin / 60) + ":" + (m < 10 ? "0" : "") + m + " h"
    }

    // 4500000 -> "4.5 Mb/s"
    function formatBitRate(bps) {
        if (!bps || bps <= 0) return "–"
        return bps >= 1000000 ? (bps / 1000000).toFixed(1) + " Mb/s" : Math.round(bps / 1000) + " kb/s"
    }

    // Audio streams always in kbps, as receivers and MediaInfo show them:
    // 1509000 -> "1509 kbps", 640000 -> "640 kbps".
    function formatAudioBitRate(bps) {
        if (!bps || bps <= 0) return "–"
        return Math.round(bps / 1000) + " kbps"
    }

    // 1536 -> "1.5 KB"; binary units, as Windows Explorer shows them.
    function formatBytes(bytes) {
        if (bytes === undefined || bytes < 0) return "–"
        const units = ["B", "KB", "MB", "GB", "TB", "PB"]
        let v = bytes
        let i = 0
        while (v >= 1024 && i < units.length - 1) { v /= 1024; ++i }
        return (i === 0 ? v.toFixed(0) : v.toFixed(v < 10 ? 2 : 1)) + " " + units[i]
    }
}
