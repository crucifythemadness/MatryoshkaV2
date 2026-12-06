# MatryoshkaV2

A video library and media center (C++20, Qt 6.10, QML) for Windows 10/11 and Linux. It is the successor of the .NET app *Matryoshka*.
* Spec: `../MatryoshkaV2 - Docs/MatryoshkaV2_Prompts.md`.
* Architecture: `MatryoshkaV2-SAD.md`.
* Milestones: `docs/ROADMAP.md`.

## Rules
* Keep `MatryoshkaV2-SAD.md` updated with every change. Bump its change log per milestone.
* User-visible changes go into the user guide `docs/user-guide/MatryoshkaV2-User-Guide.md` (new screenshots where the UI changes, taken from a scratch data folder). Rebuild its PDF with `scripts\build-user-guide.ps1`.
* Functions mostly ≤ 60 lines. Match the surrounding style. Comments explain *why*.
* File names are lower case (C++), except QML types, which are PascalCase. This keeps Linux builds working.
* All colors, fonts and spacing come from `qml/Theme.qml`. Never hard-code them in views. Font sizes go through `Theme.fs()` so the font slider works.
* Every stored path is **volume ID + relative path** (see `src/core/volumeid.h`). Never persist absolute paths of library files.
* Core logic goes in `src/core` (no QML, unit tested). QML-facing classes go in `src/app`. Core QObjects are exposed via `src/app/qmlforeign.h`.
* `Main.qml` is the composition root: C++ objects are created there and passed to views as properties.
* Never block the GUI thread with I/O on drives or network shares. Use the thread pool or a worker thread.
* Atomic writes via `JsonFile::writeObject` (`QSaveFile`).
* Commit only when the user asks.

## Build (Windows)
The tools are not on PATH; the presets set them up.
```
C:\Qt\Tools\CMake_64\bin\cmake --preset windows-mingw-debug
C:\Qt\Tools\CMake_64\bin\cmake --build --preset windows-mingw-debug
C:\Qt\Tools\CMake_64\bin\ctest --preset windows-mingw-debug
```
To run the app from the build folder, put `C:\Qt\6.10.2\mingw_64\bin` and `C:\Qt\Tools\mingw1310_64\bin` on PATH. `QT_FORCE_STDERR_LOGGING=1` shows QML warnings on stderr. `MATRYOSHKA_TEST_MKV=<file.mkv>` makes `tst_mediainforeader` read a real file.

QML pitfall: to make a binding depend on a model's `revision`, use it in an expression (`library.revision >= 0 ? library.details(id) : ({})`). A bare `library.revision;` statement can be optimised away by qmlcachegen, and the binding then never updates.

QML pitfall: two QML files must not reference each other's types (e.g. a delegate typing its owner). That is a cyclic type dependency and the app fails to load; use `var` on one side.

Self-contained test/deploy folder `deploy-win64\` (Release build + windeployqt + the QML module's `qmldir`/`qmltypes`, without which the app exits silently), plus the portable ZIP and the Inno Setup installer in `dist\` (Inno Setup 6 is installed per user via winget):
```
powershell -ExecutionPolicy Bypass -File scripts\deploy-windows.ps1 [-SkipBuild] [-SkipPackages] [-DeployDir <dir>] [-DistDir <dir>]
```
Test packaging runs use `-DeployDir/-DistDir` below `build\` (e.g. `build\pkgtest`), so `deploy-win64\` is only rebuilt when the user asks. The scratchpad path is too long for windeployqt's deep `qml\` folders. Test the installer with `/VERYSILENT /CURRENTUSER /NOICONS /DIR=build\pkgtest\installed` and uninstall it again with `unins000.exe /VERYSILENT`.

Linux (Docker Desktop must be running): build, ctest, bundle and a check in a clean `ubuntu:24.04` container. Output goes to `deploy-linux\` and `dist\`:
```
powershell -ExecutionPolicy Bypass -File scripts\deploy-linux.ps1 [-SkipVerify]
```

The app icon is regenerated only when `resources/icons/matryoshka.svg` changes:
```
cmake -S tools/iconbake -B build/iconbake -G Ninja -DCMAKE_PREFIX_PATH=C:/Qt/6.10.2/mingw_64 ...
build/iconbake/matryoshka-iconbake resources/icons/matryoshka.svg resources/app.ico resources/icons/matryoshka.png
```

## Layout
* `src/core/`:
  * appinfo, paths, jsonfile, appconfig (section defaults in `AppConfig::defaultSection`)
  * volumeid (+ `_win`/`_linux`), volumeregistry, volumemonitor
  * mediafile, mediainforeader, languages, badgeclassifier, titleparser, libraryentry, searchquery, duplicatedetector, librarystore, libraryscanner
  * playerprofile (MPC-HC / mpv command lines, player detection, libmpv options), mpvipcwatcher (mpv IPC: "window is up", position when mpv quits)
  * libmpv (run-time loader of libmpv for the integrated player), resumepolicy (which stop position is kept / offered)
  * instancechannel: single instance per data folder (local socket next to `instance.lock`), `--mediacenter`
  * tmdbcache, tmdbmatcher, tmdbclient, tmdbservice (+ `_fetch`): TMDB pipeline
  * backuparchive (+ backuprestore.cpp, `_p.h`): backup ZIP, inspect/extract, `PendingRestore` (applied in main.cpp at start-up)
* `src/app/`: main.cpp, qmlforeign.h, BuildInfo, WindowHelper, MediaKeyFilter (Windows media app commands → key events), PointerHider (hides the pointer while keys or a remote are used), FoldersModel, LibraryModel (+ librarydetails.cpp), LibraryFilterProxy, ScanController, MediaInfoStatus, PlayerController (+ playerresume.cpp), playerwindow (+ `_win`/`_other`: is the player window visible), MpvItem (+ `_events`, `_p.h`: libmpv render API item; needs the OpenGL scene graph, chosen in main.cpp when `player.kind` is `mpv-embedded`), TmdbController, BackupRestoreController. QML: PlayerView (integrated player), ResumeDialog.
* `third_party/mediainfo/`: the shipped `MediaInfo.dll` (26.10, BSD-2). It is copied into the build dir by CMake and into `deploy-win64` by the deploy script. On Linux, `libmediainfo.so.0` comes from Ubuntu and is bundled by `docker/bundle-linux.sh`.
* `third_party/miniz/`: miniz (MIT, unmodified, from Topaz) for backup ZIPs.
* `third_party/mpv/`: libmpv headers (ISC). `windows/libmpv-2.dll` (~115 MB) is not in git: `scripts\fetch-libmpv.ps1` downloads the pinned build (SHA-256 checked); the deploy script calls it. On Linux, Ubuntu's `libmpv.so.2` is bundled by `docker/bundle-linux.sh`.
* `docker/`: `Dockerfile.linux` (Ubuntu 24.04 + Qt 6.10.2 via aqtinstall), `bundle-linux.sh`, `verify-linux-package.sh`. `packaging/`: READMEs, license notices, Linux launcher + menu-entry script, `windows/matryoshkav2.iss` (Inno Setup; never change its AppId).
* `qml/`: views. `qml/components/`: themed controls.
* `resources/`: fonts (OFL), icons (white line SVGs tinted via `SvgIcon`), logos, `app.ico`, `app.rc.in`.
* `tests/`: Qt Test (`tst_*.cpp`). `tools/iconbake/`: icon renderer. `docs/`: roadmap, `signing.md` (SignPath steps), `user-guide/` (guide, images, PDF). `.github/workflows/release.yml`: Windows release build on GitHub Actions (SignPath signing once configured).

## Data
`%LOCALAPPDATA%\MatryoshkaV2\` (Windows) or `~/.local/share/MatryoshkaV2/` (Linux), containing `config.json`, `volumes.json` and `library.json` (plus `covers/` and `tmdb/` from M4). Dates in `library.json` keep milliseconds; the scanner's "unchanged" check depends on it.

## Reference projects (read-only)
* `../Topaz`: QML patterns, `libraryscanner.cpp` (scanner design for M2), backup/restore with miniz (M5), Docker Linux recipe in its CLAUDE.md.
* `../Oborcopy`: CMake presets, About dialog content, SAD structure.

## Testing the running app
* Capture the app's own window with PrintWindow (no keystrokes to the desktop). Post mouse messages only to the app's window handle.
* Never let a test click "Play" unless `config.json` points `player.executable` at a harmless stand-in, and verify the file first. Write JSON with a proper serializer (e.g. PowerShell `ConvertTo-Json`), not `printf`: unescaped backslashes are invalid JSON. In M3 a bad path made the app fall back to MPC-HC and start a real movie on the user's screen. Since then a missing configured player is reported as an error instead.
* TMDB end-to-end without a real key: a local fake server (e.g. PowerShell `HttpListener`) plus `MATRYOSHKA_TMDB_API_BASE=http://localhost:<port>/3` and `MATRYOSHKA_TMDB_IMAGE_BASE=http://localhost:<port>/t/p`. A PowerShell 5 script with non-ASCII text needs a UTF-8 BOM, or it sends garbled umlauts. Never put a real key in screenshots or logs (error texts are key-free since M4).
* Integrated player tests need a harmless clip; there is no ffmpeg/mpv.exe here. libmpv can encode one: options `o=<file.mkv>`, `of=matroska`, `ovc=libx264`, then `loadfile av://lavfi:testsrc2=duration=300:size=1280x720:rate=24` (a small throwaway C++ program in the scratchpad that loads `libmpv-2.dll`). testsrc2 draws its timecode top left, which shows whether the picture is flipped.
* With the player's "Full screen" on, the window is a borderless OpenGL window over the whole monitor and PrintWindow returns a stale frame. Screenshot the player windowed; check geometry with GetWindowRect.
* **Never seed, overwrite or delete anything in `%LOCALAPPDATA%\MatryoshkaV2`.** That is the user's real library, scan folders and settings. In M3 the tests wiped them and they could not be recovered. Run test instances with a separate data directory in the scratchpad (`MATRYOSHKA_DATA_DIR`), and seed and delete files only there.
