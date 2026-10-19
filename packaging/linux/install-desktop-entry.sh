#!/bin/sh
# Adds MatryoshkaV2 to the application menu of the current user.
# Run it again after moving this folder; remove with:
#   rm ~/.local/share/applications/matryoshkav2.desktop
set -e
HERE="$(dirname "$(readlink -f "$0")")"
APPS="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
mkdir -p "$APPS"
cat > "$APPS/matryoshkav2.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=MatryoshkaV2
GenericName=Movie library and media center
Comment=Scan, search and play your MKV movie collection
Exec="$HERE/matryoshkav2"
Icon=$HERE/share/matryoshkav2.png
Terminal=false
Categories=AudioVideo;Video;Player;
StartupWMClass=matryoshkav2
EOF
command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "$APPS" || true
echo "Menu entry created: $APPS/matryoshkav2.desktop"
