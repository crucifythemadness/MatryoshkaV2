import QtQuick

// Quality badge: resolution ("4K", "1080p", "720p", "SD"), video codec
// ("HEVC", "H.264", ...) or HDR ("HDR", "DV"). Colours encode the class so
// a column of badges can be scanned at a glance.
Rectangle {
    id: root

    property string text
    property bool large: false

    readonly property bool isHdr: text === "HDR" || text === "DV"
    readonly property var style: {
        switch (text) {
        case "4K":    return { bg: Theme.tertiary, fg: Theme.fgTertiary, border: Theme.tertiary }
        case "1080p": return { bg: Theme.primaryContainer, fg: Theme.fgPrimaryContainer, border: Theme.primaryContainer }
        case "720p":  return { bg: Theme.secondaryContainer, fg: Theme.fgSecondary, border: Theme.secondaryContainer }
        case "SD":    return { bg: "transparent", fg: Theme.fgSurfaceVariant, border: Theme.outline }
        case "HEVC":  return { bg: Theme.s10, fg: Theme.secondary, border: Theme.secondaryContainer }
        case "AV1":   return { bg: Theme.p10, fg: Theme.primary, border: Theme.primary }
        case "HDR":
        case "DV":    return { bg: "transparent", fg: "#1A1030", border: "transparent" }
        default:      return { bg: Theme.surfaceContainerHighest, fg: Theme.fgSurfaceVariant, border: Theme.outlineVariant }
        }
    }

    visible: text.length > 0
    implicitWidth: label.implicitWidth + (large ? Theme.sp3 : Theme.sp2) * 2
    implicitHeight: label.implicitHeight + (large ? 6 : 2) * 2
    radius: Theme.radiusMd
    color: style.bg
    border.color: style.border
    border.width: 1

    gradient: isHdr ? hdrGradient : null
    Gradient {
        id: hdrGradient
        orientation: Gradient.Horizontal
        GradientStop { position: 0.0; color: root.text === "DV" ? "#B892FF" : Theme.tertiary }
        GradientStop { position: 1.0; color: root.text === "DV" ? Theme.secondary : "#FF8FA3" }
    }

    Text {
        id: label
        anchors.centerIn: parent
        text: root.text
        font.family: Theme.fontFamilyMono
        font.pixelSize: root.large ? Theme.monoLg : Theme.monoSm
        font.weight: Font.Bold
        color: root.style.fg
    }
}
