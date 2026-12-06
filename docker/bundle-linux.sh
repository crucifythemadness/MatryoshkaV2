#!/usr/bin/env bash
# Builds the self-contained Linux package from the installed app (Qt libraries,
# plugins and QML modules are already there from Qt's deploy script).
# Runs inside the build container (see Dockerfile.linux).
#   bundle-linux.sh <install-prefix> <source-dir> <output-dir>
set -euo pipefail

PREFIX="$1"
SRC="$2"
OUT="$3"

VERSION="$(grep -oP '^\s*VERSION \K[0-9]+\.[0-9]+\.[0-9]+' "$SRC/CMakeLists.txt" | head -1)"
NAME="matryoshkav2-${VERSION}-linux-x86_64"
DEST="$OUT/$NAME"
QT_PLUGINS="${CMAKE_PREFIX_PATH:-/opt/qt/6.10.2/gcc_64}/plugins"

# Libraries that must come from the target system (glibc, C++ runtime, graphics
# drivers, X11/Wayland core, fonts, sound) - like the AppImage excludelist.
EXCLUDE='^(linux-vdso|ld-linux|libc\.so|libm\.so|libdl\.so|libpthread\.so|librt\.so|libresolv\.so|libutil\.so|libmvec\.so|libstdc\+\+\.so|libgcc_s\.so|libGL\.|libGLX|libEGL|libGLdispatch|libdrm\.so|libgbm\.so|libX11\.so|libX11-xcb\.so|libxcb\.so\.1|libwayland-|libfontconfig\.so|libfreetype\.so|libasound\.so)'

copy_layout() {
    rm -rf "$OUT"
    mkdir -p "$DEST"
    cp -a "$PREFIX/." "$DEST/"
    # The GTK 3 theme plugin would pull in the whole GTK stack, which must
    # match the host's. MatryoshkaV2 draws its own theme; file dialogs then
    # come from the desktop portal (xdgdesktopportal plugin) or Qt's QML dialog.
    rm -f "$DEST"/plugins/platformthemes/libqgtk3.so
    # Qt's deploy script only ships xcb. offscreen/minimal are for checks and
    # headless runs; wayland lets users opt in with QT_QPA_PLATFORM=wayland.
    cp "$QT_PLUGINS"/platforms/lib{qoffscreen,qminimal,qwayland}*.so "$DEST/plugins/platforms/"
    for d in "$QT_PLUGINS"/wayland-*; do cp -r "$d" "$DEST/plugins/"; done
    # Their Qt libraries: the plugins' RUNPATH points into the package, so
    # ldd cannot find them there yet and collect_libs would skip them.
    cp -a "$QT_PLUGINS"/../lib/libQt6Wayland*.so* "$QT_PLUGINS"/../lib/libQt6Wl*.so* "$DEST/lib/"
    mkdir -p "$DEST/lib" "$DEST/share" "$DEST/LICENSES"
    # MediaInfoLib is loaded at run time (dlopen), so ldd of the app cannot see it.
    cp -L "$(ldconfig -p | awk '/libmediainfo\.so\.0 /{print $NF; exit}')" "$DEST/lib/libmediainfo.so.0"
    # The same for libmpv (integrated player); collect_libs then adds its
    # dependencies (FFmpeg, libplacebo, ...) because it scans lib/ as well.
    cp -L "$(ldconfig -p | awk '/libmpv\.so\.2 /{print $NF; exit}')" "$DEST/lib/libmpv.so.2"
}

# Copies every shared library the binary, libraries and plugins need
# (transitively, as resolved by ldd) into lib/, except the excluded ones.
collect_libs() {
    find "$DEST/bin" "$DEST/lib" "$DEST/plugins" "$DEST/qml" -type f \( -name '*.so*' -o -perm -u+x \) \
         ! -name '*.conf' ! -name 'qmldir' ! -name '*.qmltypes' -print0 |
    xargs -0 ldd 2>/dev/null | awk '/=> \//{print $1" "$3}' | sort -u |
    while read -r soname path; do
        if ! echo "$soname" | grep -Eq "$EXCLUDE" && [ ! -e "$DEST/lib/$soname" ]; then
            cp -L "$path" "$DEST/lib/$soname"
        fi
    done
}

# Libraries copied from the system have no RUNPATH, or one into a system folder
# (libpulse: /usr/lib/x86_64-linux-gnu/pulseaudio); either way their own
# dependencies would not be found in lib/. Qt's libraries already use $ORIGIN.
set_rpaths() {
    patchelf --set-rpath '$ORIGIN/../lib' "$DEST/bin/matryoshkav2"
    for f in "$DEST"/lib/*.so*; do
        case "$(patchelf --print-rpath "$f")" in
            *'$ORIGIN'*) ;;
            *) patchelf --set-rpath '$ORIGIN' "$f" ;;
        esac
    done
}

add_extras() {
    local p="$SRC/packaging"
    install -m 755 "$p/linux/matryoshkav2.sh" "$DEST/matryoshkav2"
    install -m 755 "$p/linux/install-desktop-entry.sh" "$DEST/install-desktop-entry.sh"
    cp "$SRC/resources/icons/matryoshka.png" "$DEST/share/matryoshkav2.png"
    sed "s/@VERSION@/$VERSION/g" "$p/README-linux.txt" > "$DEST/README.txt"
    cp "$SRC/docs/user-guide/MatryoshkaV2-User-Guide.pdf" "$DEST/"
    cp "$p"/LICENSES/* "$DEST/LICENSES/"
    cp "$SRC"/resources/fonts/OFL-*.txt "$DEST/LICENSES/"
    cp "$SRC/third_party/mediainfo/LICENSE.html" "$DEST/LICENSES/MediaInfo-LICENSE.html"
    cp "$SRC/third_party/miniz/LICENSE" "$DEST/LICENSES/miniz-LICENSE.txt"
    cp "$SRC/third_party/mpv/README.md" "$DEST/LICENSES/mpv-NOTICE.txt"
    cp "$SRC/LICENSE" "$DEST/LICENSE.txt"
    sed -i 's/\r$//' "$DEST/matryoshkav2" "$DEST/install-desktop-entry.sh" "$DEST/README.txt"
}

copy_layout
collect_libs
set_rpaths
add_extras
(cd "$OUT" && tar czf "$NAME.tar.gz" "$NAME")
echo "Bundled $(ls "$DEST/lib" | wc -l) libraries into $DEST"
