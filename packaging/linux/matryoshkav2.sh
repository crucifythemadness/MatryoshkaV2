#!/bin/sh
# Starts the bundled MatryoshkaV2. Uses X11 by default (also under Wayland via
# XWayland): Wayland does not let apps place their own window, and MatryoshkaV2
# restores its window position and full-screen layout per monitor.
HERE="$(dirname "$(readlink -f "$0")")"
unset QT_PLUGIN_PATH QML2_IMPORT_PATH QML_IMPORT_PATH
export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-xcb}"
exec "$HERE/bin/matryoshkav2" "$@"
