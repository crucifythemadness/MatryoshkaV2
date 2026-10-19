import QtQuick

// Small upper-case section caption ("SCAN FOLDERS").
Text {
    font.family: Theme.fontFamilyHeadline
    font.pixelSize: Theme.labelMd
    font.weight: Font.Bold
    font.letterSpacing: Theme.lsWide
    font.capitalization: Font.AllUppercase
    color: Theme.fgSurfaceVariant
    elide: Text.ElideRight
}
