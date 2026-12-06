# MatryoshkaV2

A movie and TV series library and media center for Windows 10/11 and Linux.

![The Media Center](docs/user-guide/images/11-mediacenter-movies.jpg)

MatryoshkaV2 keeps track of your movies and series on local disks, USB drives and network shares, also while a drive is unplugged. Library mode is for the desk: scan folders, search with keywords (`4k`, `hevc`, `audio:de`, `dup`), filters and every technical detail of a file. Media Center mode is for the sofa: a poster wall for the mouse, the keyboard or a TV remote.

## Features

* **Scanning** of MKV, MP4, M2TS, TS and WebM files with MediaInfo: resolution, codec, HDR/Dolby Vision, every audio and subtitle track. Repeated scans read only new or changed files.
* **Drives are recognised by their ID**, not their letter, so the library survives changed drive letters, unplugged USB disks and sleeping network shares (with Wake-on-LAN).
* **Three Library views**: table, poster grid and card list, with a details pane.
* **TV series**: episodes are detected automatically (`S01E02`, `1x02`, season folders), with watched marks and "Continue".
* **TMDB**: posters, plots, cast and episode titles in your language (needs a free personal TMDB key).
* **Media Center**: poster wall with filters, sorting and an A–Z strip; fully usable with a FLIRC remote.
* **Players**: MPC-HC, mpv, or **mpv integrated** inside MatryoshkaV2, with audio passthrough (Dolby TrueHD/Atmos, DTS-HD) to the AV receiver and "Resume / Start over".
* **Backup & restore** of settings, library and covers in one ZIP, across Windows and Linux.

## Download

Get the latest version from the [Releases](https://github.com/crucifythemadness/MatryoshkaV2/releases) page:

| Package | |
|---|---|
| `MatryoshkaV2-<version>-setup.exe` | Windows installer (per user, no admin rights) |
| `MatryoshkaV2-<version>-win64.zip` | Windows portable |
| `matryoshkav2-<version>-linux-x86_64.tar.gz` | Linux (glibc 2.39+: Ubuntu 24.04, Mint 22, Debian 13, Fedora 40 or newer) |

The [user guide](docs/user-guide/MatryoshkaV2-User-Guide.md) ([PDF](docs/user-guide/MatryoshkaV2-User-Guide.pdf)) explains everything, with screenshots.

> Version 1.0.0 is not code-signed yet, so Windows SmartScreen may warn: click **More info › Run anyway**. Signed builds will follow (see [Code signing policy](#code-signing-policy)).

## Building from source

C++20, Qt 6.10 (Qt Quick), CMake 3.21+.

* **Windows** (Qt 6.10.2 MinGW 64-bit and the Qt tools in `C:\Qt`):
  ```
  C:\Qt\Tools\CMake_64\bin\cmake --preset windows-mingw-debug
  C:\Qt\Tools\CMake_64\bin\cmake --build --preset windows-mingw-debug
  C:\Qt\Tools\CMake_64\bin\ctest --preset windows-mingw-debug
  ```
  `scripts\deploy-windows.ps1` builds the release, the portable ZIP and the Inno Setup installer.
* **Linux**: `scripts\deploy-linux.ps1` builds, tests and bundles in an Ubuntu 24.04 Docker container (see `docker/`).

The architecture is described in [MatryoshkaV2-SAD.md](MatryoshkaV2-SAD.md).

## Code signing policy

Free code signing for the Windows releases is provided by [SignPath.io](https://about.signpath.io/), certificate by [SignPath Foundation](https://signpath.org/).

* Signed are only MatryoshkaV2's own binaries (`MatryoshkaV2.exe` and the installer), built from this repository by the [release workflow](.github/workflows/release.yml) on GitHub Actions. Third-party libraries (Qt, MediaInfo, libmpv) keep their original files.
* Committers and reviewers: [crucifythemadness](https://github.com/crucifythemadness)
* Approvers: [crucifythemadness](https://github.com/crucifythemadness)

Every signing request is approved manually by an approver.

### Privacy policy

This program will not transfer any information to other networked systems unless specifically requested by the user or the person installing or operating it:

* **TMDB** (themoviedb.org): only when the user enables TMDB and enters their own API key, MatryoshkaV2 sends movie and show titles and years to TMDB to fetch posters and details.
* **Wake-on-LAN**: only when the user clicks "Wake", a wake-up packet is sent to the user's own machine in the local network.
* **Network shares** chosen by the user as scan folders are read to list and analyse the video files, and their machines are checked with a short connection to see whether they are online.

There is no telemetry, no update check and no advertising.

## License

MatryoshkaV2 is free software under the [GNU General Public License v3.0](LICENSE). It uses Qt (LGPL v3), MediaInfoLib (BSD-2-Clause), libmpv with FFmpeg (GPL v2 or later), miniz (MIT) and the Inter, Manrope and JetBrains Mono fonts (SIL OFL); see `packaging/LICENSES` and `third_party/`.

This product uses the TMDB API but is not endorsed or certified by TMDB.
