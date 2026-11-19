# libmpv

The integrated player (Settings › Player › "mpv integrated") loads libmpv at run time (`src/core/libmpv.cpp`). There is no link dependency, and without the library the app still runs.

* `include/mpv/`: `client.h`, `render.h`, `render_gl.h` from the same build as the DLL. The client API headers are under the ISC license (see the header comments).
* `windows/libmpv-2.dll`: **not in git** (~115 MB). `scripts/fetch-libmpv.ps1` downloads the pinned build of [shinchiro/mpv-winbuild-cmake](https://github.com/shinchiro/mpv-winbuild-cmake) and checks its SHA-256. CMake copies the DLL into the build folder if it is present, and `scripts/deploy-windows.ps1` fetches it when it is missing.
* Linux: `libmpv.so.2` from Ubuntu's `libmpv2` package, bundled by `docker/bundle-linux.sh`.

The libmpv core is GPLv2+ (with FFmpeg, which is GPL in these builds). That is compatible with MatryoshkaV2's GPL-3.0. Source: https://github.com/mpv-player/mpv. The pinned Windows build is mpv commit `bcde6b93cc` (build 20261111).
