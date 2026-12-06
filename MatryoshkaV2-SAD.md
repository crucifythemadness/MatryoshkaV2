# MatryoshkaV2 – Software Architecture Document

| | |
|---|---|
| Document version | 0.7 |
| Software version | 1.0.0 (first public release: user guide, release workflow, code signing policy) |
| Last updated | 2026-11-30 |
| Status | Living document – updated with every milestone |

Parts marked **(planned Mx)** describe the agreed design of a later milestone. They are not implemented yet.

---

## 1. Introduction

### 1.1 Purpose
MatryoshkaV2 is the successor of the .NET application *Matryoshka*. It is a desktop **video library and media center**. It does three things:
* It scans user-chosen folders (local disks, USB drives, network shares, NAS) for movie files.
* It reads their technical metadata with MediaInfo and optionally enriches them with posters and plot from TMDB.
* It plays them with an external player: MPC-HC on Windows, mpv on Linux.

This document describes the architecture: building blocks, run-time behaviour, data formats, design decisions and quality measures. It is the basis for the User Guide written before 1.0.0.

### 1.2 Primary use cases
1. **Library mode** (keyboard + mouse). Manage scan folders, scan, search the whole library ("all 4K files", "audio German"). This includes files on drives that are currently **offline**.
2. **Media Center mode** (mouse, or keyboard / IR remote via a FLIRC receiver since 0.6.11, "on the sofa"). Browse only the movies that are playable right now and start one with a click or the remote's OK button.

### 1.3 Scope of version 1.0.0
* Windows 10/11 and Linux. C++20, Qt 6.10 with QML.
* Container formats (0.7.2): MKV, MP4/M4V, M2TS/MTS (single remuxes), TS and WebM by default; AVI and MOV optional (Settings › Scan). Blu-ray/DVD folders (`BDMV`, `VIDEO_TS`) and ISO images are not supported as one entry; the scanner skips disc folders.
* Movies and, since M6, TV series (episodes recognised automatically, grouped by show; see §7.6.1).
* Player: MPC-HC (Windows) and mpv (Linux) via command line.
* Optional TMDB integration with the user's own API key.
* JSON persistence. Backup/restore including covers.

### 1.4 Definitions
| Term | Meaning |
|---|---|
| Volume | A drive, partition or network share, identified by a **volume ID** independent of its drive letter or mount point |
| Volume ID | `ser:XXXXXXXX` (NTFS/FAT/exFAT serial), `uuid:…` (other Linux filesystems), `net:server/share` (network) |
| Mount root | Where a volume is mounted right now (`E:/`, `//nas/films/`, `/media/user/disk/`) |
| Scan folder | A folder the user added; stored as volume ID + relative path |
| Online / offline | A volume (scan folder) is online if it is mounted and the folder exists |
| Layout set | Sizes of the resizable panels; one set for windowed and one for full-screen mode |

---

## 2. Requirements and quality goals

### 2.1 Functional requirements (summary)
| ID | Requirement | Realised by | Status |
|---|---|---|---|
| F1 | Add any number of scan folders via folder dialog | `FoldersPanel.qml`, `FoldersModel::addFolder`, `VolumeRegistry` | M1 ✔ |
| F2 | Local, network-share and NAS sources | `VolumeId` (Windows/Linux backends) | M1 ✔ |
| F3 | Identify drives by ID, not path; user-editable drive name | `VolumeId`, `VolumeRegistry`, `RenameVolumeDialog.qml` | M1 ✔ |
| F4 | Green/red online indicator per folder | `VolumeMonitor`, `FolderRow.qml` | M1 ✔ |
| F5 | Free space per resource, if available | `VolumeMonitor::probe` (`QStorageInfo`) | M1 ✔ |
| F6 | Full screen (default) or windowed start; resizable window | `Main.qml`, `WindowHelper`, `AppConfig` | M1 ✔ |
| F7 | Global font-size slider | `Theme.fontScale`, `AppConfig::fontScale` | M1 ✔ |
| F8 | Resizable panels, two persisted layout sets, saved immediately | `LibraryView.qml`, `AppConfig::layoutValue` | M1 ✔ |
| F9 | Two modes: Library and Media Center (poster wall, chips, sorting, A–Z strip, detail overlay; mouse, keyboard or IR remote) | `TopBar.qml`, `MediaCenterView.qml`, `MovieCard.qml`, `AlphabetStrip.qml`, `MediaCenterDetail.qml` | M1 ✔ / M3 ✔, keys 0.6.11 |
| F9a | Remote control: FLIRC key map in About › Remote control; single instance; `--mediacenter` start and Start-menu hotkey Ctrl+Shift+F9 | `RemoteKeysPage.qml`, `InstanceChannel`, `matryoshkav2.iss` | 0.6.11 / 0.6.12 ✔ |
| F10 | Matryoshka app icon | `resources/icons/matryoshka.svg`, `tools/iconbake` | M1 ✔ |
| F11 | Scan for video files (0.7.2: mkv, mp4, m4v, m2ts, mts, ts, webm by default; AVI/MOV and more by choice; disc folders skipped) with progress in % and cancel | `LibraryScanner`, `ScanController`, `ScanProgressBar.qml`, `ScanSettingsPage.qml` | M2 ✔, 0.7.2 ✔ |
| F11a | Automatic scan: manual (default) or at startup + when a drive comes online | `ScanController`, `ScanSettingsPage.qml` | M2 ✔ |
| F12 | MediaInfo: video, per-track audio, subtitles; resolution, codec and HDR badges; tunable parse speed | `MediaInfoReader`, `BadgeClassifier`, `Badge.qml` | M2 ✔ |
| F13 | Search incl. technical criteria ("4K", "HEVC", "audio:de"), filter chips, sortable table | `SearchQuery`, `LibraryFilterProxy`, `LibraryTable.qml` | M2 ✔ |
| F14 | Moved files and duplicates via size + bitrate + duration | `DuplicateDetector` | M2 ✔ |
| F15 | Counts total/online/offline, size total and per resource | `LibraryModel` stats, `LibraryStatsCard.qml`, `FolderRow.qml` | M2 ✔ |
| F15a | View modes: table (M2), poster grid (M4), card list (0.6.7) | `library.viewMode`, `LibraryToolbar.qml`, `LibraryCardList.qml` | 0.6.7 ✔ |
| F16 | Playback via MPC-HC (Windows) / mpv (Linux) with configurable switches; play count / last played; minimize while playing | `PlayerProfile`, `PlayerController`, `PlayerSettingsPage.qml` | M3 ✔ |
| F16a | Integrated player "mpv integrated" (libmpv inside MatryoshkaV2, own controls, remote keys); resume position for both mpv kinds with "Resume / Start over" and progress bars | `LibMpv`, `MpvItem`, `PlayerView.qml`, `ResumePolicy`, `ResumeDialog.qml` | 0.7.0 ✔ |
| F16b | Settings › Audio & Video for both mpv kinds: audio passthrough (bitstream) to the receiver, exclusive mode, audio device, speakers, audio delay, hardware decoding, scaling, deband, deinterlace | `PlayerProfile::avOptions`, `LibMpv::audioDevices`, `AudioVideoSettingsPage.qml` | 0.7.1 ✔ |
| F17 | TMDB posters/metadata (plot, genres, rating, director, cast, backdrop), language preference + fallback, 6-month rule, Fix Match, poster grid | `TmdbService`, `TmdbCache`, `TmdbMatcher`, `TmdbController`, `FixMatchDialog.qml`, `LibraryGrid.qml` | M4 ✔ |
| F18 | Backup/restore of settings, scan folders, library and covers (one ZIP, parts selectable) | `BackupArchive`, `BackupRestoreController`, `BackupDialog.qml`, `RestoreDialog.qml` | M5 ✔ |
| F19 | About dialog (version, build date, Qt, compiler, system, license, developers, TMDB notice, About Qt, remote control keys) | `AboutDialog.qml`, `RemoteKeysPage.qml`, `BuildInfo` | M5 ✔, About Qt 0.6.4, Remote control 0.6.11 |

### 2.2 Quality goals
| Priority | Goal | Measures |
|---|---|---|
| 1 | **Performance**: the GUI never freezes, scans are fast | Drive probing and scanning run off the GUI thread. The scan pool is bounded (≤ 4 threads). MediaInfo reads only the needed fields. Views are virtualized. |
| 2 | **Robustness with offline media** | Volume IDs + relative paths. Offline entries are never deleted by a rescan. Atomic file writes (`QSaveFile`). |
| 3 | **Ease of use** | Two clear modes. Mouse-only Media Center. Toasts instead of modal errors. Every setting is saved immediately. |
| 4 | **Maintainability** | A QML-free core library with unit tests. Functions mostly ≤ 60 lines. One theme singleton. This SAD. |
| 5 | **Portability** | Platform code isolated in `volumeid_win.cpp` / `volumeid_linux.cpp`. Cross-OS volume IDs. |

### 2.3 Constraints
* Qt 6.10.2. On Windows: MinGW 13.1 64-bit (the only installed kit). On Linux: the Docker build with the same Qt version.
* Supported displays: 1920×1080 minimum. Tested sizes: 1920×1200, 2560×1440, 3440×1440, 3840×2160. No kiosk mode; the taskbar stays reachable.
* TMDB terms: non-commercial use, attribution, cached data must be no older than 6 months.

---

## 3. System context

```
                 ┌───────────────────────────── MatryoshkaV2 ─────────────────────────────┐
  User ─────────▶│ QML UI (Library mode / Media Center mode)                              │
 (keyboard,mouse)│ C++ core: volumes, scanner, library, player launcher, TMDB client      │
                 └──┬──────────────┬───────────────┬───────────────┬────────────────┬─────┘
                    │              │               │               │                │
          local / USB / network    MediaInfoLib    MPC-HC (Win)    TMDB REST API    %LOCALAPPDATA%\MatryoshkaV2
          file systems (*.mkv)     (dynamic load)  mpv (Linux)     (optional)       (JSON, covers)
```

---

## 4. Solution strategy
* **Qt Quick/QML for the UI.** It handles animated, scalable, "10-foot" style interfaces (Media Center mode) much better than Widgets.
* **C++ core library (`matryoshka_core`) without QML.** All logic is unit-testable. QML-facing classes live in `src/app`. Core classes are exposed with `QML_FOREIGN` (`qmlforeign.h`).
* **Composition root `Main.qml`.** It instantiates the C++ objects (`AppConfig`, `FoldersModel`, …) and wires them to the views via properties. This is the same pattern as Topaz: no context properties and no global singletons for state.
* **Volume ID + relative path** for every stored path. This is the key design decision for offline support.
* **Reuse from sibling projects:** the Topaz theme ("Technical Monolith"), config pattern, window logic and scanner design; the Oborcopy presets, About content and SAD structure.

---

## 5. Building block view

### 5.1 Level 1 – targets
| Target | Type | Content |
|---|---|---|
| `matryoshka_core` | static library | Non-GUI logic (`src/core`) |
| `matryoshkav2` (`MatryoshkaV2.exe` on Windows) | executable + QML module `MatryoshkaV2` | `src/app/*.cpp`, `qml/`, `resources/` |
| `tst_*` | Qt Test executables | `tests/` |
| `matryoshka-iconbake` | developer tool (`-DMATRYOSHKA_BUILD_TOOLS=ON` or standalone) | Renders `matryoshka.svg` to `app.ico` / `matryoshka.png` |

### 5.2 Level 2 – core (`src/core`)
| Unit | Responsibility |
|---|---|
| `appinfo` | Name, version (from CMake via `version.h`), build date (`cmake/BuildInfo.cmake`), Qt/compiler/platform strings |
| `paths` | Data locations below `QStandardPaths::AppLocalDataLocation` |
| `jsonfile` | Read JSON objects; atomic write via `QSaveFile` |
| `appconfig` | Options + window geometry + layout sets; keeps the whole JSON document, so unknown sections survive |
| `volumeid` (+ `_win` / `_linux`) | Identify the volume of a path; list mounted volumes; ID normalisation; relative ↔ absolute path mapping |
| `volumeregistry` | Known volumes and scan folders (add with nesting rules, re-map to a new location, remove, rename, mark seen); JSON (de)serialisation; machines behind network shares (`hosts`: MAC, IP) for Wake-on-LAN |
| `wakeonlan` (+ `_win` / `_linux`) | Wake-on-LAN: MAC parsing/format, magic packet, UDP broadcast on all interfaces, MAC lookup (SendARP / `/proc/net/arp`) |
| `folderremap` | Re-map a folder's library entries to a new volume ID + path (merge with duplicates at the target), sample files for the pre-check |
| `volumemonitor` | Periodic background probe: volume online state, current mount root, free/total space, folder reachability |
| `mediafile` | `MediaFile` (+ `VideoInfo`, `AudioTrack`, `SubtitleTrack`): one library file as volume ID + relative path with its MediaInfo data; JSON (de)serialisation |
| `mediainforeader` | Loads MediaInfoLib at run time (`QLibrary`, no SDK); `read()` with one handle per call (thread-safe) |
| `languages` | Normalises MediaInfo language codes to ISO 639-1 ("ger", "de-CH" → "de"); display names |
| `badgeclassifier` | Resolution (4K/1080p/720p/SD), codec (H.264/HEVC/AV1/…), HDR (HDR/DV) labels; channel layout |
| `titleparser` | Title + year from "Title (Year)" folders, else from release-style file names; episodes (show, season, episode, episode title) via `parseEpisode`; `applyTo(MediaFile&)` sets the kind |
| `seriesgrouper` | Groups episode files into shows (key `tv:<id>` or `s:<title>|<year>`), episode order, TMDB show id propagation, "next up" |
| `libraryentry` | `MediaFile` + derived values computed once (badges, distinct languages, episode label, lower-case search key, duplicate group) |
| `searchquery` | Parses the search text into AND-combined terms (technical tokens + free text) |
| `duplicatedetector` | Moved-file matching and duplicate groups (size + overall bitrate + duration) |
| `librarystore` | `ILibraryStore` interface + `JsonLibraryStore` (`library.json`, compact, atomic; format version 3, migrates version 1 and re-parses version 2 on load) |
| `libraryscanner` | Worker: discover → classify → parallel MediaInfo read → finalize; injectable reader for tests. 0.7.2: `defaultScanExtensions()` (also the `scan.extensions` default), `isInsideDiscFolder()` |
| `playerprofile` | `PlayerSettings` (config section `player`, kinds `mpc-hc` / `mpv` / `mpv-embedded`) and the MPC-HC / mpv command lines (incl. `--start`); `avOptions()`: Settings › Audio & Video as mpv options (0.7.1); `embeddedOptions()`: libmpv options for the integrated player; player auto-detection (registry, Program Files, PATH) |
| `mpvipcwatcher` | mpv JSON IPC client: reports when mpv's video window exists (`vo-configured`), polls `time-pos` (1 s) and observes `duration`; `stopped(pos, dur)` when mpv closes the channel (0.7.0) |
| `libmpv` | Loads libmpv at run time (`QLibrary`, like MediaInfo; `libmpv-2.dll` / `libmpv.so.2`), function pointers typed from the vendored headers (`third_party/mpv/include`), client API major 2 required; `tryLoad()` for tests (0.7.0) |
| `resumepolicy` | When a stopped playback keeps a position (≥ 1 min, not within 2 min / 5 % of the end) and when Play offers it; `formatTime` (0.7.0) |
| `instancechannel` | Single instance per data folder (0.6.12): the instance holding `instance.lock` listens on a local socket (named pipe / Unix socket, current user only, name from a hash of the data folder); a later start sends its arguments and exits; `activationRequested(mediaCenter)`; `--mediacenter` |
| `tmdbcache` | `TmdbMovie` + local cache (`tmdb/<id>.json`, `covers/<id>.jpg`, `covers/<id>_backdrop.jpg`); refresh after 150 days, expiry after 180 days |
| `tmdbmatcher` | Title normalisation (case, accents, ä→ae, punctuation), similarity (Levenshtein), year rule, best candidate |
| `tmdbclient` | Async REST client: v3 key or v4 token, ≤ 4 parallel requests, 429 `Retry-After`, key-free error texts |
| `tmdbshowcache` | `TmdbShow` (+ seasons, episodes) and its cache in `tmdb/tv/`, `covers/tv/` (own id space); same refresh/expiry rule |
| `tmdbservice` (+ `_fetch`, `_tv`) | Pipeline: search (3 attempts) → match → details (+ fallback language) → poster/backdrop → cache; one fetch per movie for many files; `TmdbSettings` (config section `tmdb`) |
| `backuparchive` (+ `backuprestore.cpp`) | Backup ZIP (miniz, streamed through `QFile` callbacks): `create`, `inspect`, `extract` into the staging folder; `PendingRestore` puts staged files in place at start-up |

### 5.3 Level 2 – app (`src/app`, `qml/`)
| Unit | Responsibility |
|---|---|
| `main.cpp` | Application setup: name (fixes the data folder), instance lock + pending restore, single instance (`InstanceChannel`: listen, or hand over and exit), OpenGL scene graph when `player.kind` is `mpv-embedded` (0.7.0), bundled fonts, Basic style, loads `Main.qml` |
| `qmlforeign.h` | Registers `AppConfig` as QML type and the `InstanceChannel` created in `main.cpp` as QML singleton |
| `BuildInfo` (singleton) | AppInfo for QML |
| `WindowHelper` (singleton) | Per-screen available geometry, physical resolution, screen at point; `keyName()` for the key test (0.6.13); `isPlayKey()`: media Play / Play-Pause and Ctrl+P, used by the poster wall and both detail overlays (0.6.14) |
| `MediaKeyFilter` (native event filter, main.cpp) | Windows: turns `WM_APPCOMMAND` Play / Pause / Play-Pause / Stop (separate remote buttons, which arrive as app commands only and which Qt drops) into key events for the focused window; unaccepted commands go on to Windows (0.6.13) |
| `PointerHider` (event filter, main.cpp) | Hides the mouse pointer after 3 s without mouse movement or at once on a key press (override cursor `Qt::BlankCursor`), and sends `QEvent::Leave` to the windows so Qt Quick drops all hover states and forgets the pointer position: a resting pointer marks nothing while the remote is in charge. Real movement (spurious moves at the same position are ignored), a click or the wheel shows it again. Not while a native dialog is in front (no focus window) or the app is in the background (0.6.15) |
| `FoldersModel` | List model of scan folders + live volume status; owns `VolumeRegistry` and `VolumeMonitor`; emits `probeCompleted`, `volumeCameOnline`, `folderRemoved`; resolves online folders to `ScanRoot`s; `remapFolder(row, url)` → `folderRemapped`; Wake-on-LAN support (`folderswake.cpp`: `hostName` role, `sleepingHosts`, `hostInfo`, `setHostMac`, MAC learning) |
| `LibraryModel` | All library files (`LibraryEntry` rows) + online state per row; stats (incl. movie/episode counts); `details(id)` (`librarydetails.cpp`); `setWatched`; TMDB TV per show (`libraryshows.cpp`: candidates, show matches, show posters, kind override); debounced background save |
| `LibraryFilterProxy` | Kind (`mediaType`: Movies / Series switch), search (`SearchQuery`), facet filters, sorting (natural, case-insensitive titles; episodes of a show in season/episode order) |
| `ScanController` | Owns the scanner's worker thread; queues/merges requests; applies results; auto-scan logic; toast messages |
| `MediaInfoStatus` (singleton) | MediaInfo availability/version/path for the settings page |
| `PlayerController` | Starts the player as a child process (online + file + executable checks), records the play, reports start/exit for minimize/restore; command preview for the settings page. 0.7.0: `embeddedPlayRequested` for the integrated player, resume (`playerresume.cpp`: one `MpvIpcWatcher` per external mpv, `embeddedStopped`, `resumeOffer`), `libmpvVersion`, `embeddedReady` (OpenGL active), `embeddedOptions`. 0.7.1: `audioDevices` / `refreshAudioDevices` (`LibMpv::audioDevices` on the thread pool) |
| `MpvItem` (`mpvitem.cpp`, `mpvitem_events.cpp`, `mpvitem_p.h`) | `QQuickItem` with a child `MpvSurface` (`QQuickFramebufferObject`): libmpv render API (OpenGL) into the surface's FBO; properties position/duration/paused/ended/tracks/volume, commands, `finished(pos, dur, reachedEnd)`. `MpvHandle` is shared by item and renderer (render context freed before mpv); `MpvNotifier` queues mpv's callbacks to the GUI thread; a file waits until the render context exists (`renderReady`), because `vo=libmpv` fails without one. 0.7.4: renders with `MPV_RENDER_PARAM_BLOCK_FOR_TARGET_TIME = 0` (Qt paces the frames; mpv must not wait in the render thread). 0.7.5: mpv runs only while a movie plays: `stop()` deletes the surface (Qt drops node + renderer at the next sync: render context freed, then mpv destroyed by the last handle owner); the next `load()` starts a new mpv and surface. Volume/mute picked with the keys carry over unless Settings changed the volume. (Toggling `ItemHasContents` instead crashed in `QQuickFramebufferObject::updatePaintNode` on the second movie.) |
| `DisplayKeepAwake` (`displaykeepawake.cpp`, `_win`/`_other`) | 0.7.4: keeps the display on while the integrated player plays (`Main.qml`: `playerView.active && !playerView.paused`). Windows `SetThreadExecutionState(ES_DISPLAY_REQUIRED \| ES_SYSTEM_REQUIRED)`, Linux `org.freedesktop.ScreenSaver.Inhibit` (Qt6::DBus, Linux only). 0.7.5: read-only `displayOn` from `RegisterPowerSettingNotification(GUID_CONSOLE_DISPLAY_STATE)` on `window` (native event filter, `WM_POWERBROADCAST`; dimmed counts as on; always true on Linux). `Main.qml` minimizes the window without activation while the display is off (only when MatryoshkaV2 is the active window) and restores it in its full-screen/windowed state when it is on again; `onScreensChanged` is ignored meanwhile. `MATRYOSHKA_TEST_DISPLAY_OFF_MS` simulates off/on for tests |
| `AppLog` (`applog.cpp`) | 0.7.5: `qInstallMessageHandler` writing info/warning/error lines with time stamps to `logs/matryoshka.log` (flushed per line, previous log kept as `.old`, only by the instance holding the data-folder lock); logs start, display state, screens added/removed, minimize/restore, mpv start/release |
| `PlayerView.qml`, `ResumeDialog.qml` | The integrated player over the whole window: video, controls that hide after 3 s (seek bar, ±10 s, play/pause, stop, audio/subtitle cycling, volume), remote keys; "Resume at … / Start over" (emits only after it has fully closed, so the player keeps the focus) |
| `TmdbController` | Owns `TmdbCache`, `TmdbShowCache` + `TmdbService`; matches shows too (one request per show), completes new seasons; applies Settings › TMDB; startup refresh and auto match; Fix Match API; links the cache into `LibraryModel` (display titles, posters, details) |
| `BackupRestoreController` | Backup, inspect and restore on the thread pool with progress and Cancel; category sizes; data folder; restart to finish a restore
| `WakeController` | Wake-on-LAN run: sends the packet (again every 15 s), TCP check of the share ports, done when the volume is online, 60 s limit, Cancel; `WakeDialog.qml` shows it |
| `LibraryFilterProxy` (2nd instance) | Media Center has its own proxy with `onlineOnly: true`, `mediaType: "movie"`, its own sorting (config section `mediacenter`) and the A–Z `initial` filter |
| `SeriesModel` | One row per show, built with `SeriesGrouper` from `LibraryModel` (reset on library reset; play/watched/online changes are merged into a debounced refresh that only emits `dataChanged` while the set of shows is unchanged, so the wall keeps its scroll position); `details(key)` (seasons, episodes, next up), `initials()`, `keyOfFile()`, `revision` |
| `SeriesFilterProxy` | Media Center series wall: `onlineOnly`, A–Z `initial`, the same sort keys as the movie wall (title, newest episode, year, last played episode) |
| `Main.qml` | Composition root, window placement, full screen/windowed, shortcuts |
| `Theme.qml` | The only QML singleton for design tokens: colors, fonts, spacing, `fontScale` |
| `TopBar.qml` | Logo, mode switch, About, settings, full screen; minimize/close in full screen |
| `LibraryView.qml` | `SplitView`: FoldersPanel / library / details, persisted widths |
| `FoldersPanel.qml`, `FolderRow.qml`, `RenameVolumeDialog.qml` | Scan-folder management (rescan, re-map, rename, remove; re-map with a pre-check of a few files) |
| `LibraryToolbar.qml`, `ScanProgressBar.qml` | Movies / Series switch, search field, filter chips, count, view mode, Scan all; live scan progress with Cancel |
| `LibraryTable.qml`, `LibraryRow.qml` | Virtualized sortable table with resizable, persisted column widths (splitter model: dragging a header boundary trades width between its two neighbours; `fitWidths()` shrinks the columns to the table so none is cut off, Title takes the rest); Series mode swaps "Year" for "Ep." and "Episode title" and names the title column "Show"; rows marked by file id (`LibraryView.selectedId` is the only selection; table and grid only emit `selectRequested`). If a filter hides the selection, `LibraryView` selects the first match |
| `DetailsPane.qml`, `DetailsHeader.qml` | Title, badges, location (incl. offline wording), video/audio/subtitle/file details, other copies |
| `LibraryStatsCard.qml` | Library totals in the folders panel |
| `MediaCenterView.qml`, `MovieCard.qml`, `AlphabetStrip.qml`, `MediaCenterDetail.qml` | Media Center mode: Movies / Series switch, poster wall, quality chips, sort buttons, A–Z strip, detail overlay with Play; keyboard / remote handling (`wallKey`, §7.9) |
| `SeriesCard.qml`, `MediaCenterSeriesDetail.qml` | Show poster (unwatched badge / ✓) and the show overlay: Continue, season tabs, Mark season watched, episode list with watched toggle and Play |
| `components/PosterPlaceholder.qml`, `components/PosterImage.qml` | Generated poster (gradient per title, initial, title, year); `PosterImage` shows the cached TMDB cover (rounded via `MultiEffect` mask) and falls back to the generated one |
| `LibraryGrid.qml` | Library view mode "Poster grid" (click selects, double-click plays) |
| `LibraryCardList.qml`, `LibraryCard.qml` | Library view mode "Card list": one wide card per movie (poster thumbnail, title + year + ✓ watched, quality badges). Line 2 has columns sized in mono characters (`FontMetrics` in the list, so every card lines up): audio (4 codes + "+N"), subtitles (takes the free space, at least 2 codes + "+N"), length, size, drive (24 chars). On narrow cards subtitles shrink first, then the drive to 12 chars, then audio to 2 codes, then the drive elides; length and size never shrink. Selection and keys as in the table |
| `TmdbInfo.qml`, `FixMatchDialog.qml`, `FixMatchResult.qml`, `TmdbProgressLine.qml` | TMDB block of the details pane (movies and episodes, "Created by" for shows); manual matching with a Movie / Series switch; progress line with Stop |
| `TmdbSettingsPage.qml`, `TmdbAttribution.qml` | Settings › TMDB; TMDB logo + required notice |
| `PlayerSettingsPage.qml` | Settings › Player |
| `AudioVideoSettingsPage.qml` | Settings › Audio & Video (0.7.1): mpv kinds only, MPC-HC gets a hint to LAV bitstreaming |
| `SettingsDialog.qml`, `ScanSettingsPage.qml` | Settings sections: General (M1; data folder + reset in M5), Scan & MediaInfo (M2) |
| `BackupSettingsPage.qml`, `BackupDialog.qml`, `RestoreDialog.qml` | Settings › Backup & Restore and its two dialogs |
| `AboutDialog.qml`, `RemoteKeysPage.qml` | About MatryoshkaV2 (facts as in Oborcopy + TMDB notice), "About the developers", "About Qt" (the text of `QMessageBox::aboutQt`, themed, scrolls in a low window; the app has no Qt Widgets) and "Remote control" (0.6.11: the FLIRC key table, wider page, scrolls; `openPage("remote")`, Shift+F1). One `page` property switches between them; Backspace goes back, arrows/Page Up/Down scroll |
| `components/` | Themed controls: buttons, switch, radio, slider, text field, popup, toast, status dot, space bar, empty state, SVG icon, badge, filter chip, segmented control (mode switch, Movies / Series), big chip (Media Center), busy ring (Wake dialog) |

---

## 6. Run-time view

### 6.1 Start-up
1. `main()` sets the application name `MatryoshkaV2` (data folder) and takes the instance lock (`instance.lock`). If a restore is staged, it is put in place now, before anything reads the data folder (§6.8). Then the bundled fonts (Manrope, Inter, JetBrains Mono) are loaded.
   * Single instance (0.6.12): with the lock, `InstanceChannel::listen()`. Without it (another instance runs), the arguments are sent to that instance and the process exits; on Windows `AllowSetForegroundWindow(ASFW_ANY)` first, because this process owns the foreground right from the user's key press. The running instance's `Main.qml` gets `activationRequested(mediaCenter)` and comes to the front (`WindowHelper::restoreToForeground`); with `--mediacenter` it also switches to Media Center and full screen. After "Restore and restart" nothing is handed over (the old instance is quitting), and if no instance answers within 3 s the start goes on as before (hung instance, or a version before 0.6.12).
   * `--mediacenter` at a first start: Media Center in full screen (if the display allows it), whatever the start settings say.
2. `Main.qml` creates `AppConfig` (reads `config.json`) and `FoldersModel`. `FoldersModel` reads `volumes.json` and starts `VolumeMonitor`, which probes immediately and then every `scan.pollSeconds` (2–30 s, default 5; Settings › Scan & MediaInfo › Drives). It also probes at once when the OS reports a network change (`QNetworkInformation::reachabilityChanged`).
3. The window starts **hidden**. `Component.onCompleted` decides where it goes:
   * If "start in full screen" is on and the target screen is at least 1920×1080 **device pixels**: a frameless window covering the screen's available geometry.
   * Otherwise: windowed, at the saved geometry (clamped to the screen and re-centered if off-screen) or at 80 % of the screen, centered.
4. After 800 ms `layoutSettled` becomes true. Only then are geometry changes saved, so start-up transients never overwrite the stored geometry.

### 6.2 Adding a scan folder
`FolderDialog` → `FoldersModel::addFolder(url)` → `VolumeId::identify(path)` → `VolumeId::relativePath(mountRoot, path)` → `VolumeRegistry::addFolder`:
* Same folder → rejected ("already in the list").
* Folder inside an existing folder → rejected ("already covered").
* Folder containing existing folders → added, and the children are absorbed.

Then `volumes.json` is written, the monitor gets the new list, and an immediate probe follows.

### 6.2a Re-mapping a scan folder (0.6.1)
For a folder that moved or is reached differently on this machine, e.g. `D:\Filme` (`ser:…`) on one PC and `\\nas\filme` (`net:nas/filme`) on the Media Center PC after a restore. Removing and adding the folder would delete its entries (play counts, watched marks, TMDB matches) and scan everything as new files.
1. **Re-map…** (hover button of a folder row). It is available online and offline, and disabled while any scan runs: a running scan writes its file list back at the end and would undo the re-map.
2. A folder dialog picks the new location.
3. **Check** (`LibraryModel::checkRemap`, on the thread pool): up to 5 files of the folder, spread over it (`FolderRemap::sampleFiles`), are looked up at the new location (exists + same size). The target drive is identified there too, as that can touch a network share. If none of them is found, a ConfirmDialog asks "Re-map anyway?".
4. **Apply:** `FoldersModel::remapFolder(row, url)` → `VolumeRegistry::remapFolder`.
   * The folder keeps its row and `addedAt`.
   * Folders at or inside the target are absorbed. If the target already was a scan folder, the result is *merged*.
   * A target inside another folder drops the record (that folder covers it).
   * The old volume record is pruned if unused. Its drive name moves to the target drive if that drive was not known before.
5. `folderRemapped` → `LibraryModel::remapFolderEntries` → `FolderRemap::remapFiles`.
   * Every entry inside the folder gets the new volume ID + path; ids and history stay.
   * An entry already known at the target path (the new location was scanned before) is a duplicate: it is dropped, and its newer play state or a TMDB match the kept entry lacks is taken over.
   * `library.json` is saved **at once**, not debounced, because `volumes.json` already points to the new location.
6. Toast: "Re-mapped: N file(s) now on "<drive>". M duplicate(s) merged." There is no automatic scan; with auto-scan on, the drive coming online may start one, and unchanged files are reused.

### 6.3 Volume monitoring
`VolumeMonitor::refreshNow()` starts `probe()` on the global thread pool with `QtConcurrent::run`. At most one probe is in flight; a request during a probe schedules one re-run.

The probe does the following:
1. `VolumeId::mounted()` lists the mounted volumes. This does no I/O on network servers.
   * **Host check (0.6.3).** Every machine behind a network volume (`VolumeId::networkHost`) gets a TCP connect to ports 445, 139, 2049, 22, 443 and 80, all in parallel in a local `QEventLoop` with one 1.5 s deadline (`VolumeMonitor::reachableHosts`). A host that has answered once (`m_trustedHosts`; remembered across sessions since 0.6.5 as `hosts.<name>.portCheck` in `volumes.json`, loaded before the first probe) and now answers on none of the ports is offline at once, and its shares are not touched: `QFileInfo`/`QStorageInfo` on a vanished SMB server block in the redirector for 20–60 s, which used to delay the next result by that much. A host that never answered (e.g. sshfs on another port) keeps the file-system check, so the TCP check can never hide a working share.
2. Each known volume is matched by ID.
3. Network volumes are additionally checked with `QFileInfo::isDir`. A mapped drive can exist while its server is down; an unmapped UNC share is reached directly.
4. `QStorageInfo` reads free and total space.
5. Each scan folder is checked for existence.

On the GUI thread, `FoldersModel::onMonitorUpdated` records new mount roots and labels in the registry (persisted on change) and refreshes the rows. It then emits `probeCompleted`, and `volumeCameOnline(id)` for every offline→online transition. The first probe is only the baseline and is never reported as a transition.

### 6.3a Wake-on-LAN (0.6.2)
For a machine providing network shares that sleeps or hibernates (its folders are offline, its movies missing).
* **Machine:** `VolumeId::networkHost(id)`, the first part of a `net:` ID (`net:nas/filme` → `nas`, without `user@`). The host table in `volumes.json` (`hosts`, §8.3) holds its MAC and last IPv4 address. It is shared by all its shares, so it survives re-maps, and it is pruned with the last volume of that machine.
* **Learning the MAC:** after a probe, every online network volume whose host was not looked up yet this session gets a `QtConcurrent::run` (`FoldersModel::learnMacs`) that does `QHostInfo::fromName` → IPv4 → `WakeOnLan::lookupMac`:
  * Windows: `SendARP` (iphlpapi).
  * Linux: `/proc/net/arp`.

  This only works in the same network segment; behind a router ARP sees the router. A MAC typed in by the user is therefore never overwritten by a learned one; only its IP is updated.
* **Waking** (`WakeController`, one instance in `Main.qml`; opened by `WakeDialog` from a folder row's power button or a Media Center "Wake <machine>" chip, shown for `FoldersModel::sleepingHosts`, i.e. machines whose shares are all offline, after the first probe):
  1. `prepare(volumeId)`: machine, share, stored IP plus an async `QHostInfo::lookupHost`, and the MAC. With a known MAC the dialog starts at once; otherwise it asks for it (validated by `WakeOnLan::parseMac`, saved as "entered by hand").
  2. `wake()`: the magic packet (6 × `FF` + 16 × MAC, 102 bytes) goes by UDP to 255.255.255.255 and to every IPv4 interface broadcast, ports 9 and 7. It is sent again every 15 s.
  3. Every 3 s, a `QTcpSocket` connect to the host on 445 (SMB) and 2049 (NFS) with a 2 s timeout. The regular probe would hang on the sleeping share for 20–45 s; as soon as a port answers, `FoldersModel::refresh()` asks for a probe at once.
  4. The volume is online (`statusChanged`) → `finished(true)`: the dialog closes and a toast says "<machine> is awake.". With auto-scan on, the usual "drive came online" scan follows.
  5. After **60 s** (`MATRYOSHKA_WAKE_TIMEOUT` shortens it for tests) the dialog shows hints (Wake-on-LAN in BIOS/UEFI and network adapter, also for hibernation; same network; MAC) and **Try again**. Cancel, ✕ or Esc stop waiting.

### 6.4 A library scan
1. `ScanController::scanAll()` / `scanVolume()` / `scanFolder()` gets the **reachable** folders from `FoldersModel::scanRoots()`. Offline folders are never scanned.
2. The roots are queued; a request during a running scan is merged and runs afterwards.
3. `buildRequest()` adds the current library (`LibraryModel::files()`) and the `scan`/`mediainfo` config sections, and sends the request to the worker thread (queued signal).
4. The `LibraryScanner::run()` phases:
   1. **Discover:** `QDirIterator` over each root with the extension filters. Files below a `BDMV` or `VIDEO_TS` folder are skipped (0.7.2): a disc folder holds menus, extras and playlists as numbered streams, not single movies. Reports "N files found", throttled to 10/s.
   2. **Classify:** a file with the same volume ID + relative path + size + mtime (ms precision) as before is reused **without reading**.
   3. **Read:** new or changed files are read by MediaInfo with `QtConcurrent::blockingMapped` on a local `QThreadPool` (threads 1–4; the network setting applies if any root is on a network volume), in chunks of 25. Percent = done/total × 92. Title/year come from `TitleParser`; re-read files keep their id, `addedAt` and `tmdbId`.
   4. **Finalize (92 → 100):** files under a scanned root that are gone become *vanished*. `DuplicateDetector::matchMoved` pairs vanished with new files (the moved file keeps its identity). The library = untouched entries of other/offline roots + unchanged + updated + new.
5. A cancelled scan returns `cancelled` and nothing is applied. Otherwise `LibraryModel::setFiles()` rebuilds the rows (badges, duplicate groups), refreshes the stats and saves `library.json` 1 s later on the thread pool.

### 6.5 Automatic scan
`scan.autoScan = "startupAndOnline"`: after the **first** probe `ScanController` scans all reachable folders, and on `volumeCameOnline(id)` it scans that volume's folders. With the default `"manual"` nothing happens automatically. Because unchanged files are not read again, an automatic scan of an unchanged library takes about a second (116 files on this machine).

### 6.6 Playing a movie
1. Play is triggered by Enter or a double-click in the table, the **Play** button in the details pane, or the **Play** button in the Media Center overlay. All of these call `Main.qml` → `playFile(id)` → `PlayerController::play(id, currentScreen)`.
2. The checks, each reported as a toast:
   * The volume must be online; otherwise: "This movie is on 'Black WD 4TB', which is offline".
   * The file must exist.
   * A *configured* executable must exist. There is no silent fallback to another player.
   * Otherwise an auto-detected player must be found.
3. `PlayerProfile::arguments()` builds the command line (§7.8). The player is started as a **child** `QProcess`, so its exit is noticed. `~PlayerController` releases a running process instead of destroying it, because `QProcess` would kill it.
4. `LibraryModel::markPlayed()` sets `lastPlayedAt` and increments `playCount`, and `library.json` is saved.
5. With `minimizeWhilePlaying`, the window minimizes **as soon as the player's window is visible**, not when the process starts:
   * **MPC-HC (Windows):** `PlayerWindow::isVisible()` is polled every 250 ms. It looks for a visible, unowned top-level window (≥ 64 px) whose process image file name equals the player executable. Matching by name also catches an already running MPC-HC that took over the file.
   * **mpv (Linux X11/Wayland and Windows):** mpv is started with `--input-ipc-server=<unique socket/pipe>`. `MpvIpcWatcher` connects with `QLocalSocket` (retrying every 200 ms), observes `vo-configured`, and reports when it becomes `true`. Wayland forbids enumerating other windows, so the player's own IPC is the portable route.
   * After detection MatryoshkaV2 waits 500 ms (switch to full screen), then emits `minimizeRequested`. If nothing is detected within **10 s**, it minimizes anyway.
   * Measured on Windows: player window after 573 ms, minimized after 1087 ms.
   * The window is minimized with `WindowHelper::minimizeWithoutActivation()` (Windows: `SW_SHOWMINNOACTIVE`). Qt's `showMinimized()` activates the window, so a full-screen MPC-HC lost the focus and minimized itself to the taskbar. Afterwards `PlayerWindow::activate()` brings the MPC-HC window to the foreground and restores it if needed.
6. When the player process exits, `PlayerController` emits `playbackFinished` and the window is restored (`WindowHelper::restoreToForeground`: `SW_RESTORE`, then `SetForegroundWindow` with `AttachThreadInput` to the current foreground thread, because a background process may not take the foreground otherwise; then the full-screen/windowed geometry is re-applied). MPC-HC (0.6.9): if a window of the same executable is still open, the file was handed to an already running instance; the controller polls (1 s) until that window is gone, then emits `playbackFinished`. A player quit before its window was seen stops the minimize watch, so MatryoshkaV2 is not minimized afterwards. mpv (no window enumeration) keeps the rule "a run under 5 s = handed over, stay minimized".
7. **Resume (0.7.0).** `playFile` first asks `PlayerController::resumeOffer`; for the mpv kinds a stored position that `ResumePolicy::shouldOffer` accepts opens `ResumeDialog` ("Resume at 1:12:05" / "Start over"), which calls `play(id, screen, startMs)`. External mpv always gets the IPC channel (not only for minimize) and `--start=<s>`; its watcher reports the last polled `time-pos` when mpv quits, and `ResumePolicy::positionToStore` turns it into `resume` (0 clears it). MPC-HC keeps its own position memory and gets no prompt.
8. **mpv integrated (0.7.0).** No process: `embeddedPlayRequested` → `Main.qml` remembers the focused item, applies the player screen (with the player's "Full screen" option the window covers the whole display, `screenGeometry`, whatever the taskbar option says) and opens `PlayerView`, which loads the file into `MpvItem` (`start` option set before `loadfile`, because loadfile's option argument changed in mpv 0.38 and Ubuntu 24.04 ships 0.37). Stop (Back/Esc/Stop key, right click), the end of the file (with "Close when the movie ends") or closing the app call `embeddedStopped` → resume; the previous window state and focus come back. Needs the OpenGL scene graph: until the restart after choosing the player, Play reports "Restart MatryoshkaV2…"; without libmpv it reports that too.

### 6.7 TMDB
1. **Start:** `TmdbController` loads the cache. Once config and library are wired and TMDB is usable (enabled + key), it waits 1.5 s, then refreshes movies older than 150 days. With *auto match* it also matches files never tried (`tmdbId == 0`, no `tmdbChecked`, not manual).
2. **After every scan:** `LibraryModel::filesReplaced` triggers the same "match missing" step.
3. **Matching one file** (`TmdbService`):
   1. Search with title + year, then title only, then the part before " - " / ":".
   2. `TmdbMatcher::bestMatch` picks the movie (§7.10). If none qualifies: `notFound` → `tmdbChecked` is stored and the file is not retried automatically.
   3. A movie fresh in the cache is used as is. Otherwise its details are fetched with `language`, credits and images (`include_image_language=<pref>,<fallback>,null`). A missing plot/tagline is taken from the fallback language.
   4. The poster (preferred language → fallback → textless → default) and the backdrop (textless first) are downloaded. Then `tmdb/<id>.json` is written.
   5. The file gets `tmdbId` and `LibraryModel` rebuilds its row: display title and year, search key (TMDB titles, genres, director, cast), poster.
   6. Several files waiting for the same movie share one fetch.
4. **Fix match:** the user searches and chooses a movie → `assign()` → `tmdbManual = true`, which automatic matching never changes. *Not on TMDB* stores `tmdbId = 0` + manual. If the chosen movie cannot be loaded, the error is shown.
5. **TV shows** (`tmdbservice_tv.cpp`, M6): episodes are never searched as movies. `LibraryModel::tmdbShowCandidates` sends **one request per show** (its parsed title + year, all its file ids, the seasons the user has):
   1. `search/tv` with the same three attempts (year as `first_air_date_year`).
   2. `tv/{id}` (credits, images), with the plot from the fallback language if needed.
   3. One `tv/{id}/season/{n}` per season the user has. Empty or placeholder episode names ("Episode 3", "Folge 3") and missing plots are filled from the fallback language. A season TMDB does not know (404) is stored empty, so it is not asked for again.
   4. Poster and backdrop, then `tmdb/tv/<id>.json`.

   All files of the show get `tmdbShow`. A fresh cached show that has all requested seasons needs no request. After a scan, matched shows with newly scanned seasons are completed (`tmdbShowSeasons(true)` → `refreshShows`), and new episodes inherit the show id (`SeriesGrouper::propagateShowIds`). Fix match for an episode searches shows and applies to the whole show; *Not on TMDB* marks the whole show. Choosing the other kind (Movie / Series) also changes the file's kind (`LibraryModel::setMediaType`, pinned with `typeManual`).
6. **Errors:** 401 stops all TMDB work and shows "TMDB rejected the API key". No automatic requests follow until the key is changed. Over HTTP/2 Qt reports the 401 only as `AuthenticationRequiredError`, which is mapped to 401. Running matches are tracked, so start-up and post-scan matching never request the same file twice. Other network errors leave the file untried (retried next time). Error texts never contain the URL or key.

---

### 6.8 Backup and restore
**Archive.** One ZIP laid out like the data folder: `manifest.json` (`app`, `format` 1, `version`, `created`, `categories`), `config.json` (*settings*), `volumes.json` (*folders*), `library.json` (*library*), `covers/…` and `tmdb/…` (*covers*). JSON is deflated; JPEGs are stored uncompressed (already compressed). miniz reads and writes through `QFile`/`QSaveFile` callbacks, so paths are Unicode-safe and covers are never all in memory. A cancelled or failed backup leaves no file (`QSaveFile::cancelWriting`).

**Backup.** Settings › Backup & Restore › *Back up…*: the dialog shows the size of each part (computed on the thread pool), all parts are on by default. After the file is chosen, `BackupArchive::create` runs on the thread pool; progress is reported by bytes (at most 1000 updates), Cancel is an atomic flag.

**Restore.**
1. *Choose…* → `BackupArchive::inspect` (thread pool): the manifest must name MatryoshkaV2; the parts actually present are offered (all on).
2. *Restore and restart* (confirmed) → `extract` unpacks the chosen parts into `<data>/restore-pending/` and writes `restore.json` **last**, so an interrupted extraction is never applied. Entry names with `..`, `\`, `:` or a leading `/` are rejected (zip slip).
3. `restartToFinishRestore()` starts a new instance with `--finish-restore` and quits.
4. The new instance waits up to 20 s for the old one's instance lock (it may still be saving), then `PendingRestore::apply` replaces each chosen file, and the `covers`/`tmdb` folders as a whole (rename to `.old`, move in, delete), and removes the staging folder.

Applying at start-up instead of live means no model has to reload, and the running app can never write its in-memory state over restored files. A restore staged while another instance holds the lock is applied at the next start.

## 7. Key algorithms and rules

### 7.1 Volume identification
| Platform | Local disk | Network |
|---|---|---|
| Windows | `GetVolumePathNameW` → root; `GetVolumeInformationW` → serial → `ser:XXXXXXXX`; `DRIVE_REMOVABLE` → removable | UNC path → share root; mapped drive → `WNetGetConnectionW` → UNC; ID `net:server/share` (lower case) |
| Linux | `QStorageInfo::device()` → canonical device → `/dev/disk/by-uuid` → UUID. NTFS/FAT/exFAT: low 32 bits → `ser:XXXXXXXX` (same as Windows); others `uuid:<uuid>`; btrfs subvolume appended as `@subvol`. Below `/media`, `/run/media`, `/mnt` → removable | cifs/smb3/nfs/sshfs: mount source → `net:server/share` |

So a USB disk formatted NTFS gets the **same ID on Windows and Linux**. The Windows serial is the low half of the 64-bit NTFS serial that Linux reports as the UUID.

Fallback: `dev:<device>`. It is not stable across reboots and is used only when no UUID exists.

### 7.2 Paths
* Relative paths use `/` separators and have no leading or trailing `/`. The empty string is the volume root.
* Path comparisons are case-insensitive on Windows and case-sensitive on Linux (`VolumeId::samePath`, `isInside`).
* The display path is the current mount root + relative path, or the last known mount root for offline volumes.

### 7.3 Window rules
* "Full screen" means a frameless window over the **available** geometry, not `Window.FullScreen`, so the taskbar stays reachable. F11 toggles. Since 0.6.19 Settings › General › "Keep the taskbar visible in full screen" (`general.fullscreenKeepTaskbar`, default on) can switch to the whole **screen** geometry; Windows then puts the taskbar behind the window while MatryoshkaV2 is active. The change applies at once (`Main.qml` `keepTaskbar` binding). The integrated player's full screen always uses the whole screen. A taskbar or resolution change while in full screen re-applies the geometry (`WindowHelper.screensChanged`).
* The minimum for full screen is 1920×1080 device pixels: logical size × devicePixelRatio, so 4K at 150 % qualifies.
* Windowed geometry is saved 500 ms after the last move or resize. Full-screen geometry is never saved.

### 7.4 Font scale
`Theme.fontScale` (0.8–1.6, step 0.05) multiplies every font-size token via `Theme.fs(px)`. Control heights and the top bar scale with it. OS display scaling is applied by Qt on top.

### 7.5 Badges (`BadgeClassifier`)
| Badge | Rule |
|---|---|
| **4K** / **1080p** / **720p** / **SD** | width ≥ 3200 or height ≥ 1800 / w ≥ 1800 or h ≥ 1000 / w ≥ 1200 or h ≥ 700 / else. Width-first, so scope films (1920×800, 3840×1600) get the right class |
| **H.264** / **HEVC** / **MPEG-2** / **VC-1** / raw | MediaInfo `Format` AVC / HEVC / MPEG Video / VC-1 / AV1, VP9, … |
| **DV** / **HDR** | `HDR_Format` contains "Dolby Vision" / any other non-empty value (HDR10, HDR10+, HLG); details show the full format |

### 7.6 Title and year (`TitleParser`)
1. The parent folder matches `^(.+?)\s*\(((?:19|20)\d{2})\)` → "Kraehen (2023) - German Documentation" gives *Kraehen*, 2023.
2. Otherwise the file name: dots/underscores become spaces, and the title ends at the first year or release tag (2160p, x265, bluray, web, german, dl, …), e.g. `the.epstein.files.2024.1080p.hdtv.h264-cbfm.mkv` gives *the epstein files*, 2024.
3. Otherwise the file base name.

Episodes are checked first (`parseEpisode`, `applyTo`); only files that are no episode get the movie rules above.

### 7.6.1 Episodes and shows
* **Episode or movie.** A file is an episode if its parent folder is a season folder (`Season 01`, `Staffel 1`, `Saison 3`, `Series 2`, `Specials` = season 0), or if its name has a marker: `S01E02`, `s1e2`, `S01.E02`, multi-episode `S01E01E02` / `S01E01-E02` / `S01E01-02`, or `1x02`. Markers need a separator on both sides, so `1920x1080` and `x264` never match. Everything else is a movie. Not supported: `Show - 05` outside a season folder.
* **Inside a season folder** a bare number is enough: `E05`, `Ep 05`, `Folge 05`, `05 - Title`, `Title - 05`; without one the episode number is 0 and the file sorts by name.
* **Show name:** the folder above the season folder (`Dark (2017)` → *Dark*, 2017), else a `Title (Year)` parent folder, else (1.0.0) for a per-episode release folder with the same marker (`ZeroZeroZero.S01E01.Der.Deal.1080p-PL3X\pl3x-zerozerozero.s01e01-1080p.mkv`) a `Title (Year)` folder above it, then the release folder before its marker; else the file name before the marker (a trailing year becomes the show year: `The.Office.2005.S03E10` → *The Office*, 2005), else the parent folder (`Dark/S02E05.mkv`).
* **Episode title:** the text after the marker up to the first release tag, resolution or year (`Show.S01E02.Cats.in.the.Bag.1080p` → *Cats in the Bag*); in a per-episode release folder the folder's text wins, because scene file names are often obfuscated.
* `title`/`year` of an episode hold the show, so sorting, search and the A–Z strip work unchanged.
* **Kind forced by the user** (`typeManual`, from Fix Match in M6 step C) is kept by every re-parse.
* **Grouping** (`SeriesGrouper`): by TMDB show id once matched, else by normalised title + year. An episode without a year joins the only show of that title that has one. Order: season (Specials last) → episode → file name.
* **Watched** = play count > 0. "Mark watched/unwatched" sets the count to 1/0.
* **Next up:** the first unwatched online episode after the last watched one, else the first unwatched one (gaps are offered again later); Specials are never "next"; two files of one episode count as watched if either is.
* **Migration:** `library.json` version 1 knew only movies. On load, version 1 files are re-parsed once (string work only, about 1 ms per 1,000 files, on the GUI thread as part of the existing load) and saved as version 2. Files that turn out to be episodes lose an automatic movie match (it was wrong); a manual movie match pins the file as a movie. Version 3 (1.0.0) has the same fields: loading version 2 re-runs `applyTo` once for every file (the scanner never re-parses unchanged files), so parser improvements reach existing libraries; user state and a forced kind are kept. Older app versions read version 3 unchanged.
* **TMDB:** episodes are never matched as movies (`tmdbCandidates` skips them).

### 7.7 Search (`SearchQuery`)
All terms must match (AND). Technical tokens: `4k 2160p uhd 1080p 720p sd`, `hevc h265 x265 h264 avc x264 av1 vp9 mpeg2`, `hdr dv`, `audio:<lang> sub:<lang>` (code like `de`/`ger` or a name prefix like `german`), `online offline dup`, `year:2023` or a bare year. Anything else (or `"quoted text"`) is a substring of the precomputed search key: title, year, file name, folder name, drive name. The filter chips add facet filters on top of the text.

### 7.8 Player command lines (`PlayerProfile`)
| Setting | MPC-HC | mpv |
|---|---|---|
| file | first argument (native separators) | last, after `--` (protects names starting with `-`) |
| start playing | `/play` | always |
| close after playback | `/close` (only together with `/play`) | default; off → `--keep-open=yes` |
| full screen | `/fullscreen` | `--fs` |
| monitor (0 = same as MatryoshkaV2 → index of its screen in `QGuiApplication::screens()` + 1) | `/monitor N` | `--screen=N-1 --fs-screen=N-1` |
| volume 0–100 (-1 = player's own) | `/volume N` | `--volume=N` |
| mute | `/mute` | `--mute=yes` |
| new instance / background / view preset | `/new`, `/nofocus`, `/viewpreset 1–3` | – |
| window detection (minimize while playing), resume position | window enumeration, no argument | `--input-ipc-server=<channel>`, always since 0.7.0 (left out if the user's extra arguments set their own; then no resume) |
| resume (0.7.0) | – (MPC-HC remembers positions itself) | `--start=<seconds>` |
| preferred languages | from MPC-HC's own settings | `--alang=de,en --slang=de` |
| extra arguments | appended (split like a shell) | inserted before `--` |

**mpv integrated** has no command line. `PlayerProfile::embeddedOptions()` gives the libmpv options: fixed `keep-open=yes`, `osc=no`, `input-default-bindings=no`, `input-vo-keyboard=no`, `osd-level=0`, `terminal=no`, then `avOptions(…, true)`, then volume, mute, `alang`/`slang`, then the extra arguments written as `--name=value`, `--flag` (= yes) or `--no-flag` (= no). Later entries win; other entries are ignored and listed in Settings › Player.

**Audio & Video (0.7.1, both mpv kinds).** `PlayerProfile::avOptions()` is the only mapping from the `player` keys to mpv options:

| Key (default) | mpv option |
|---|---|
| `audioOutput` (`passthrough`) + `audioPassthrough` (`ac3,eac3,dts,dts-hd,truehd`) | `audio-spdif=<codecs>` (only known codecs, no duplicates; `decode` or an empty list → none). Despite the name this is IEC 61937 bitstreaming, over HDMI as well as S/PDIF |
| `audioExclusive` (true) | `audio-exclusive=yes` (WASAPI exclusive: no mixer and no 48 kHz resampling; needed for TrueHD / DTS-HD) |
| `audioDevice` (`auto`) | `audio-device=<name>` |
| `audioChannels` (`auto`) | `audio-channels=auto` / `7.1,5.1,stereo` / `5.1,stereo` / `stereo` (always set: mpv's own `auto-safe` may fall back to stereo) |
| `audioDelayMs` (0) | `audio-delay=<s>` (±5 s) |
| `hwdec` (`auto-safe`) | `hwdec=auto-safe` / `auto-copy` / `no` (always set; replaces the fixed 0.7.0 default) |
| `videoQuality` (`standard`) | `high` → `scale=cscale=ewa_lanczossharp`, `dscale=mitchell`. Single options instead of `profile=high-quality`, because a profile cannot be undone on the running mpv |
| `deband`, `deinterlace` (false) | `deband=yes`, `deinterlace=yes` |

The external mpv gets these as `--name=value` before the extra arguments; settings left "off" add nothing there, so its `mpv.conf` still applies. The integrated mpv (`explicitDefaults`) gets every option with an explicit value. The reason is that its instance lives for the whole session. Before each movie, `MpvItem::applyOptions` sets only the values that changed (the last entry per name wins), and runs `ao-reload` when an `audio-*` option changed. Up to 0.7.0, the options were set only when mpv was created, so a changed setting needed a restart. A volume picked with the keys stays for the next movie unless Settings changed it. While audio is passed through, `MpvItem::passthrough` (observed `audio-out-params/format`, `spdif-*`) replaces the volume slider with "<format> → receiver".

`LibMpv::audioDevices()` lists the outputs with a short-lived mpv instance (`vo=null`, `idle=yes`, property `audio-device-list`), on the thread pool. Only the main outputs are kept (`wasapi/…`; on Linux `pipewire/`, `pulse/`, `alsa/`), since an OpenAL or SDL entry would switch mpv away from WASAPI. The page refreshes the list each time it is shown.

The executable is found as follows. MPC-HC: the configured path, then `HKCU/HKLM\Software\MPC-HC\MPC-HC\ExePath`, then `C:\Program Files\MPC-HC\mpc-hc64.exe`, then PATH. mpv: the configured path, then PATH, then `C:\Program Files\mpv\mpv.exe`. The Windows default is MPC-HC and the Linux default is mpv; both can be chosen on both platforms.

### 7.9 Media Center rules
* Only online movies are shown: a separate `LibraryFilterProxy` with `onlineOnly`, so a drive going offline removes its movies at once.
* Filtering needs no keyboard: quality chips (All / 4K / 1080p / 720p, HDR), sort buttons (A–Z, newest added, year, last played; saved in config section `mediacenter`), and the A–Z strip (`initial` filter). `LibraryFilterProxy::initialOf` maps umlauts to their base letter and digits/other to "#". Letters without movies are dimmed.
* The grid has at least 3 columns (cell about 230 px × font scale). Cards are fully clickable, lift on hover and show a play hint.
* Detail overlay: closed by ✕, a click outside the panel, or the **right mouse button** (the "back" gesture on the sofa).
* The overlay takes all mouse input with `MouseArea`s (scrim and panel), not `TapHandler`s. A `TapHandler` only grabs passively, so clicks used to reach the poster underneath and open another movie. Wheel and hover are swallowed too. The same rule holds in dialogs (0.6.10): the TMDB logo and the links of the About dialog are `MouseArea`s, and `ThemedPopup`'s background ends every press inside a dialog, so no pointer handler in a dialog can select a movie behind it.
* **Keyboard / remote control** (0.6.11). A FLIRC USB receiver turns IR remote buttons into key presses, so the remote needs no code of its own; the key map is in About › Remote control (`RemoteKeysPage.qml`, kept in sync with the handlers below).
  * Poster wall: the active wall has the focus whenever the Media Center is shown, after a Movies/Series switch and after an overlay closes. The view's `Keys.onPressed` (`wallKey`) handles everything; the GridView's own key navigation is off. Arrows move, Page Up/Down by a screen, Home/End; Enter opens the details, Media Play, Play/Pause or Play plays the movie (or the show's next episode) at once (Media Pause is left to the player); F3 cycles the sort order; letters A–Z / digits filter like the A–Z strip (same key again = all); Backspace/Esc clears that filter.
  * Areas (0.6.13, TV-style): `zone` is "wall", "header" or "strip". The wall keeps the keyboard focus all the time; the areas only move a ring (`BigChip.keyFocus`, `SegmentedControl.keyFocusValue`, `AlphabetStrip.keyLetter`, `Theme.focusRingWidthSm`). Up in the top row (or on an empty wall) goes to the header, Right in the last column to the A–Z strip; Tab / Shift+Tab cycle wall → header → strip. Header: Left/Right along `headerItems` (ids "type:", "wake:", "res:", "hdr:", "sort:" in reading order), OK activates, Down/Back returns. Strip: Up/Down over the letters that have titles, OK filters, Left/Back returns. `viewKey` handles Tab, F3 and letters for all areas, then `wallKey` / `headerKey` / `stripKey`. Moving the mouse resets to the wall. Movies/Series has no key of its own any more (Tab was the Yellow button; now header).
  * The focus frame (`keyFocus` on `MovieCard`/`SeriesCard`: the hover look) shows only after a key press (`keyNav`) and goes away when the mouse really moves (more than 4 px in scene coordinates, so the wall scrolling under a resting pointer does not count). The first key after the mouse only shows the frame (on the current poster if it is in view, else on the top-left visible one); OK and Play do the same, so they never act on a poster the user cannot see.
  * Movie overlay: Enter/Space/Play plays, Backspace/Esc closes; a light ring (`Theme.focusRing`) on Play. Show overlay: a cursor (-1 = Continue, 0… = episode row) moved with Up/Down/Home/End, Left/Right and Page Up/Down change the season, Enter/Play plays, W toggles the watched mark. Both overlays accept every key, so nothing reaches the wall behind them. Buttons in the overlays have `focusPolicy: Qt.NoFocus`, so a click never takes the keys away. Since 0.6.16 the season chips are an area of their own (`seasonsFocus`, ring `seasonRing` over the seasons plus "Mark season watched"): Tab toggles list ↔ chips, Down from Continue and Up from the first episode stop there; Left/Right show the season at once, OK goes to its first episode.
  * Global shortcuts (F1, Shift+F1, F11, Ctrl+1/2, Ctrl+,) stay in `Main.qml`; keys that the views use are not global shortcuts, so they do nothing in Library mode or in a text field.
* The **Play** row always stays inside the panel, whatever the screen height, font scale or amount of text. The panel is capped at the window height. Header (title max. 2 lines, meta, badges) and Play row keep their size, and only the middle part (languages, TMDB line, plot, cast) shrinks:
  * The plot takes the height that is left and is shortened with "…". `maximumLineCount` comes from a hidden full-length copy, because the visible text's own `implicitHeight` shrinks once it is elided.
  * At most 10 audio and 10 subtitle language chips, then "+N". The TMDB line and the cast are limited to 2 lines.
  * The middle part is clipped as a last resort (e.g. font 160 % on a 720p screen). The poster is also bounded by the window height.

### 7.10 TMDB matching and the 6-month rule
* **Normalisation:** lower case, `ä/ö/ü/ß` → `ae/oe/ue/ss` (so the folder "Kraehen" matches "Krähen"), accents removed, `&` → "and", punctuation → space. "Avatar - Fire and Ash" equals "Avatar: Fire and Ash".
* **Similarity:** 1 − Levenshtein distance / longer length, against the TMDB title and the original title (the better one counts).
* **Qualifies if** similarity ≥ 0.8 **and**, when the file's year is known, the release year is within ±1. A remake with the same title is therefore never chosen for the original. Score = 0.8 × similarity + year bonus (0.2 exact, 0.1 ±1); ties go to the earlier (more relevant) TMDB result.
* **Display:** a matched file shows the TMDB title and year (preferred language); sorting, A–Z and search use them. A matched episode shows the TMDB show name, the TMDB episode title (if TMDB has one), the show poster/backdrop and the episode plot (else the show plot); its search key adds show names, genres, creators and cast.
* **TV ids** are a separate id space at TMDB: shows are stored in `tmdb/tv/` and `covers/tv/` and referenced by `tmdbShow`, so a show and a movie with the same number never mix (test `showAndMovieWithTheSameId`).
* **Cache age** (TMDB terms: at most 6 months): refreshed automatically after **150 days**, and **not shown at all after 180 days** (`TmdbCache::isExpired`). Titles, posters and texts then fall back to the file's own data until the refresh succeeds.

### 7.11 Moved files and duplicates (`DuplicateDetector`)
* **Key:** size + overall bitrate + duration (bitrate/duration narrow the key only when known). No content hashing, so it costs nothing beyond the scan.
* **Moved:** within one scan, a vanished file and a new file with the same key are paired one-to-one. The new file keeps the old id, `addedAt`, play history and `tmdbId`. Exception (0.6.8): if the parsed title, year or kind changed (the user renamed the folder/file to fix them), an automatic TMDB match (`tmdbId`, `tmdbShowId`, `tmdbCheckedAt`) is dropped (`MediaFile::dropStaleTmdbMatch`), so `matchMissing()` after the scan matches it again from the new name. A match chosen via Fix match (`tmdbManual`) is kept.
* **Duplicates:** files sharing a key form a group (`⧉` after the title, `dup` search, "Duplicates" chip, "Also on" in the details).

---

## 8. Data and persistence

### 8.1 Locations
| File | Content |
|---|---|
| `%LOCALAPPDATA%\MatryoshkaV2\` (Windows), `~/.local/share/MatryoshkaV2/` (Linux) | Data folder (`QStandardPaths::AppLocalDataLocation`) |
| `config.json` | Options, window geometry, layout sets |
| `volumes.json` | Known volumes + scan folders |
| `library.json` | Library files with MediaInfo data (compact JSON) |
| `tmdb/<id>.json`, `covers/<tmdb_id>.jpg` | TMDB cache (M4) |
| `instance.lock` | `QLockFile` of the running instance (M5); stale when its process is gone |
| `restore-pending/` | Staged restore, applied and removed at the next start (§6.8) |

All files are written atomically with `QSaveFile`. The JSON layer sits behind small classes, so it can be replaced later; the library is accessed only through `ILibraryStore` (SQLite is a possible future implementation).

### 8.2 `config.json`
```json
{
  "general": { "startFullscreen": true, "fullscreenKeepTaskbar": true, "startMode": "library", "fontScale": 1.0 },
  "window":  { "x": 248, "y": 108, "width": 2048, "height": 1152, "screen": "\\\\.\\DISPLAY1", "configured": true },
  "layout":  {
    "windowed":   { "foldersPanel": 340, "detailsPane": 420, "col.drive": 150, "col.codec": 112 },
    "fullscreen": { "foldersPanel": 380, "detailsPane": 480 }
  },
  "scan":      { "autoScan": "manual", "threads": 4, "networkThreads": 2, "pollSeconds": 5, "extensions": ["mkv", "mp4", "m4v", "m2ts", "mts", "ts", "webm"] },
  "mediainfo": { "parseSpeed": "normal", "libraryPath": "", "readTrackTitles": true },
  "library":   { "viewMode": "table", "sortKey": "title", "sortAscending": true },
  "mediacenter": { "sortKey": "title", "sortAscending": true },
  "player":    { "kind": "mpc-hc", "executable": "", "fullscreen": true, "play": true, "closeAfterPlayback": true,
                 "newInstance": false, "monitor": 0, "volume": -1, "mute": false, "viewPreset": 0, "noFocus": false,
                 "audioLanguage": "", "subtitleLanguage": "", "extraArguments": "", "minimizeWhilePlaying": true,
                 "audioOutput": "passthrough", "audioPassthrough": "ac3,eac3,dts,dts-hd,truehd", "audioExclusive": true,
                 "audioDevice": "auto", "audioChannels": "auto", "audioDelayMs": 0, "hwdec": "auto-safe",
                 "videoQuality": "standard", "deband": false, "deinterlace": false }
}
```
`player.kind` is `mpc-hc`, `mpv` or `mpv-embedded` (0.7.0; read by `main.cpp` before the window exists to choose the OpenGL scene graph). Every `AppConfig` setter saves immediately and only when the value changed. Feature areas get their own sections. `AppConfig::section()` merges the stored values over `AppConfig::defaultSection()`, the single place for defaults. QML pages use `sectionValue()` / `setSectionValue()` and bind through `revision`. Table column widths (`col.<key>`) live in the layout sets.

### 8.4 `library.json`
```json
{ "version": 2, "files": [ {
  "id": "5c0e…", "vol": "ser:3E0E3469", "path": "Users/…/Movies/German/7 Days (2010)/7 Days.mkv",
  "size": 4660000000, "mtime": "2025-11-02T18:04:11.532Z", "type": "movie", "title": "7 Days", "year": 2010,
  "dur": 6660000, "br": 5600000, "mi": true, "added": "…", "scanned": "…",
  "video": { "w": 1920, "h": 1080, "fmt": "AVC", "prof": "High@L4.1", "hdr": "", "scan": "Progressive",
             "bits": 8, "fps": 23.976, "dar": 1.778, "br": 4800000 },
  "audio": [ { "lang": "de", "fmt": "E-AC-3", "title": "", "ch": 6, "br": 640000, "def": true, "forced": false } ],
  "subs":  [ { "lang": "de", "fmt": "UTF-8", "title": "", "def": false, "forced": true } ],
  "tmdb": 12345, "plays": 2, "played": "2026-10-18T19:36:05.120Z" } ] }
```
Keys are short because the file holds one object per video. Dates carry **milliseconds**, because the scanner compares the stored mtime exactly. `type` is `movie` or `episode` (format version 2, M6). Episodes add `show`, `showYear`, `s` (season, 0 = Specials), `e` (episode, omitted if unknown), `e2` (last episode of a multi-episode file), `epTitle` and, once matched, `tmdbShow` (TMDB TV id; never mixed with the movie id `tmdb`). `typeManual: true` marks a kind chosen by the user. `title`/`year` hold the show for episodes. `tmdb` is set from M4 on. `plays`/`played` (play count, last played) are written once a movie has been played and survive rescans and moves. `resume` (ms, 0.7.0) is where an mpv playback was stopped; written only when > 0, kept across rescans, taken from the newer playback when a re-map merges duplicates, cleared by Mark watched / unwatched. `tmdbManual: true` marks a "Fix match" choice; `tmdbChecked` (date) records an automatic attempt, also when nothing was found.

### 8.5 TMDB cache (`tmdb/`, `covers/`) and config
```json
{ "id": 1001, "title": "7 Tage", "originalTitle": "Les 7 jours du talion", "overview": "…", "tagline": "…",
  "releaseDate": "2010-03-11", "runtime": 112, "genres": ["Thriller", "Drama"], "voteAverage": 6.4,
  "voteCount": 412, "directors": ["Daniel Grou"], "cast": [{ "name": "Claude Legault", "character": "Bruno Hamel" }],
  "posterPath": "/p1001de.jpg", "backdropPath": "/b1001.jpg", "language": "de-DE",
  "fetchedAt": "2026-10-18T20:54:09.639Z" }
```
Posters are stored as `covers/<id>.jpg` and backdrops as `covers/<id>_backdrop.jpg`, so they are also shown while offline.

TV shows (M6) use the subfolders `tmdb/tv/<id>.json` and `covers/tv/<id>.jpg` / `<id>_backdrop.jpg` (the movie cache reads `tmdb/*.json` non-recursively, and the backup takes `tmdb/` and `covers/` with all subfolders):
```json
{ "id": 70523, "name": "Dark", "originalName": "Dark", "overview": "…", "tagline": "", "firstAirDate": "2017-12-01",
  "genres": ["Krimi", "Drama"], "creators": ["Baran bo Odar"], "voteAverage": 8.4, "voteCount": 7000, "cast": […],
  "posterPath": "/dark.jpg", "backdropPath": "/darkbd.jpg",
  "seasons": [ { "number": 1, "name": "Staffel 1",
                 "episodes": [ { "number": 1, "name": "Geheimnisse", "overview": "…", "airDate": "2017-12-01", "runtime": 51 } ] } ],
  "language": "de-DE", "fetchedAt": "…" }
```
Only the seasons the user has are stored. The same 150/180-day rule applies to the whole show (`TmdbShowCache`). Config section `tmdb`: `{ "enabled", "apiKey", "language": "de-DE", "fallbackLanguage": "en-US", "region": "CH", "posterSize": "w500", "backdrops": true, "backdropSize": "w1280", "cast": true, "autoMatch": true }`.

### 8.3 `volumes.json`
```json
{
  "version": 1,
  "volumes": [
    { "id": "ser:5E6F7A8B", "kind": "removable", "label": "WD4TB", "userName": "Black WD 4TB",
      "lastMountRoot": "F:/", "fsType": "NTFS", "totalBytes": 4000787030016,
      "freeBytes": 812345678901, "lastSeen": "2026-10-18T17:55:00Z" }
  ],
  "scanFolders": [
    { "volumeId": "ser:5E6F7A8B", "relativePath": "Films/2023", "addedAt": "2026-10-18T17:50:00Z" }
  ]
}
```
Optional since 0.6.2: `"hosts": { "nas": { "mac": "D4:5D:64:01:02:03", "ip": "192.168.1.20", "learnedAt": "…", "portCheck": true } }`, the machines behind network shares for Wake-on-LAN (§6.3a). An empty `learnedAt` means the MAC was entered by hand. `portCheck` (0.6.5, written only when true) means the machine answered the TCP check of `VolumeMonitor` (§6.3) once; a record may then exist without a MAC. A host entry is dropped with the last volume of that machine.

A volume record is dropped when its last scan folder is removed or re-mapped elsewhere (§6.2a); a re-map onto a drive that was not known before carries the drive name (`userName`) over.

---

## 9. Concurrency
| Work | Thread | Notes |
|---|---|---|
| UI, models, config writes | GUI thread | Config/registry files are small; writes are atomic |
| Volume probe | Global `QThreadPool` via `QtConcurrent::run` | One probe at a time. TCP host check first (parallel, 1.5 s deadline, local event loop on the pool thread); file-system checks on a reachable share may still block for seconds without affecting the UI |
| Wake-on-LAN | MAC lookup (`QHostInfo::fromName` + SendARP) on the global pool, once per machine and session; packet + TCP port check (2 s timeout) asynchronous on the GUI thread | The sleeping share is never touched by a blocking call while waiting; only when its port answers is a probe requested |
| Library scan | Dedicated worker `QThread` (`ScanController`), MediaInfo reads on a per-scan `QThreadPool` (1–4) via `QtConcurrent::blockingMapped` in chunks of 25 | Topaz `LibraryScanner` pattern. `cancel()` sets an atomic flag (checked per file while discovering, per chunk while reading). On exit the thread gets 5 s, then it is leaked rather than destroyed while running |
| MediaInfo | One MediaInfo handle per file; library loading guarded by a mutex | MediaInfoLib instances are independent, so parallel reads are safe |
| Library save | Global `QThreadPool` (`QThreadPool::start`) with a copy of the data, debounced 1 s | Synchronous save in `~LibraryModel` if a save is still pending |
| TMDB | GUI thread, asynchronous `QNetworkAccessManager` (no blocking); ≤ 4 requests in flight | Callbacks chain the pipeline; cache writes are small atomic files; `cancelAll()` drops late replies by generation counter |
| Backup / inspect / restore, part sizes | Global `QThreadPool` via `QtConcurrent::run` (`BackupRestoreController`), one job at a time | Progress and results are posted back with queued calls; the destructor cancels and waits for a running job |

---

## 10. User interface concept
* **Theme.** The Topaz "Technical Monolith" dark theme: surfaces separated by tone, not borders; violet primary, teal secondary, orange tertiary. Fonts: Manrope (headlines), Inter (body), JetBrains Mono (paths, numbers), all bundled.
* **Top bar.** Logo, centered mode switch (Library / Media Center), About, settings and full-screen buttons. In full screen it also has minimize and close, because there is no window frame.
* **Library mode.** Three resizable columns: scan folders | library | details.
  * *Left:* scan folders (status dot, drive name, path, free space, "N movies · M episodes · size", rescan/rename/remove on hover) and the library totals card (movies, episodes, online, offline, total size).
  * *Middle:* toolbar (**Movies | Series** switch, search, filter chips, "N of M", view mode, **Scan all**), the scan progress bar (only while scanning), and the table. Offline rows are dimmed. Click a header to sort; drag the line between two headers to move it (the left column grows, the right one shrinks, both stop at their minimum). The columns always fit the table. Series mode is always the table (the poster wall for series is Media Center): columns Show, Ep. (`S01E02` + ✓ when watched), Episode title, then quality … drive; the switch is saved as `library.mediaType`.
  * *Right:* details of the selected file. For offline files the location reads "On 'Black WD 4TB' (offline) in /Films/2023". Episodes show "S01E02 · Episode title" under the show and a **Mark watched / unwatched** button.
  * **View modes** (`library.viewMode`): table (M2), poster grid (M4) and card list (0.6.7). Grid and card list are for movies only; series are always the table.
* **Media Center mode.** Mouse, keyboard or IR remote (FLIRC, 0.6.11; keys in §7.9 and About › Remote control), larger type.
  * Header "Ready to play" with the count, quality chips and sort buttons.
  * The header is one row when it fits, otherwise two (0.6.6): title, Movies | Series and Wake chips above; quality chips left and sort buttons right below. The decision uses the implicit widths of both groups, so it cannot loop. As a last resort each chip group scrolls sideways in a `ChipScroller` (wheel or drag, thin scroll bar only while it overflows), so a small window, a large font or many sleeping machines never push the poster wall and the A–Z strip out of the window. Wake chips are sorted by machine name.
  * A poster wall of the online movies, with a generated poster per title until M4 brings covers.
  * An A–Z strip on the right.
  * A click on a card opens the detail overlay: big title, year, length, size, badges, audio and subtitle languages, a large **Play** button, and the play count.
  * Close the overlay with ✕, a click outside, or the right mouse button.
  * The Play button is always visible inside the overlay. A long plot is shortened with "…", and long language lists end in "+N".
  * **Movies | Series** switch next to the heading (saved as `mediacenter.mediaType`). Series shows one poster per show with "N unwatched" or ✓; the quality chips are hidden, sorting and the A–Z strip apply to shows. Each wall keeps its own scroll position.
  * A click on a show opens the show overlay: title, year, seasons/episodes/unwatched, a big **Continue: S02E05** button (**Play S01E01** if nothing is watched yet; "All episodes watched." or "The next episode is on a drive that is not connected." otherwise), season tabs (starting at the season of the next episode), **Mark season watched/unwatched**, and the episode list (label, title, length, ✓ toggle, Play; offline episodes dimmed and not playable). The list scrolls inside the panel (mouse wheel or drag); instead of a scrollbar, soft fades at its top/bottom edge show that there is more.
* **Feedback.** A toast at the bottom for confirmations and errors. Modal dialogs are used only for real decisions (remove folder, rename drive).
* **Settings.** General (display, start mode, font size, data folder with *Open folder*, *Reset all settings…*), Scan & MediaInfo, Player, TMDB, Backup & Restore. *Reset* keeps window placement, panel sizes and the TMDB key.
* **Shortcuts.** F1 About, Shift+F1 About › Remote control, F11 full screen, Ctrl+1 / Ctrl+2 mode, Ctrl+, settings, Ctrl+F search, F5 scan all, ↑/↓/PgUp/PgDn/Home/End in the table and the card list, arrows/PgUp/PgDn/Home/End in the poster grid (0.6.13), Enter / double-click = play (M3). Switching to Library mode (Ctrl+1, the remote's Red button, or a click) gives the visible list the keyboard focus (`LibraryView.focusList`, 0.6.13), so a remote can browse the details there; Tab in the Library is otherwise unchanged. Media Center keys: §7.9. Windows: Ctrl+Shift+F9 (Start-menu hotkey of "MatryoshkaV2 Media Center", installer) starts the app or brings it to the front in the Media Center.

---

## 11. Command line
MatryoshkaV2's own command line knows one option (0.6.12): `--mediacenter` starts in the Media Center in full screen, or, if MatryoshkaV2 is already running, brings that instance to the front in the Media Center (§6.1). The internal `--finish-restore` is used by "Restore and restart" (§6.8).

Mostly, MatryoshkaV2 *produces* command lines for the external players (§7.8). For example, with the defaults on monitor 2:
* MPC-HC: `mpc-hc64.exe "D:\Movies\Heat (1995)\Heat.mkv" /play /close /fullscreen /monitor 2`
* mpv: `mpv --fs --screen=1 --fs-screen=1 -- "/media/movies/Heat (1995)/Heat.mkv"`

Settings › Player shows the exact command line for the current settings. Resume positions (`/startpos`, `--start`) are not used, because MatryoshkaV2 cannot learn where playback stopped. MPC-HC and mpv remember positions themselves.

---

## 12. Build, test and deployment

### 12.1 Build (Windows)
CMake presets (`CMakePresets.json`): `windows-mingw` (Release) and `windows-mingw-debug`. They use `C:/Qt/6.10.2/mingw_64`, MinGW 13.1 and Ninja from `C:/Qt/Tools`. None of these are on PATH; the presets set the paths.
```
C:\Qt\Tools\CMake_64\bin\cmake --preset windows-mingw-debug
C:\Qt\Tools\CMake_64\bin\cmake --build --preset windows-mingw-debug
```
The version is defined once in `project(MatryoshkaV2 VERSION …)` and flows through `version.h`, `AppInfo`, `BuildInfo` and `app.rc`. The build date is regenerated on every build.

### 12.2 Tests
Qt Test, run with `ctest --preset windows-mingw-debug` (`QT_QPA_PLATFORM=offscreen`).
| Test | Covers |
|---|---|
| `tst_volumeid` | Serial/UUID/network ID normalisation (Windows ↔ Linux), relative/absolute path mapping, nesting, identify + mounted on the real machine |
| `tst_volumeregistry` | Add rules (duplicate, nested, absorb), prune, rename survives remount, JSON round trip, probe online/offline; re-map: in place with addedAt, merge, target inside another folder, move on the same volume, drive name carried over only to a new drive; hosts round trip and pruning |
| `tst_wakeonlan` | MAC formats (colons, dashes, Cisco dots, bare), invalid/zero/broadcast rejected, magic packet layout, `/proc/net/arp` parsing, `networkHost` |
| `tst_folderremap` | Path mapping (root ↔ subfolder, Windows case), only the folder's entries move, merge with a fresh duplicate keeps id/plays/TMDB and takes a newer play, spread sample |
| `tst_appconfig` | Defaults, immediate persistence, separate layout sets, font-scale clamping, unknown sections survive, reset keeps window/layout/TMDB key |
| `tst_backuparchive` | Round trip of all parts, restore of chosen parts only, covers folders replaced (not merged), cancel leaves no file, empty data folder, non-backup / missing files rejected |
| `tst_titleparser` | "Title (Year)" folders (real names from the test machine), release-style file names, fallbacks; episodes: season folders, SxxEyy/NxNN, multi-episode, scene names, Staffel/Specials, per-episode release folders with obfuscated file names (1.0.0), non-episodes (resolution, `e01` alone, `Show - 05`), `applyTo` incl. a forced kind |
| `tst_librarystore` | Episode fields round trip, movies omit them, version 1 → 2 migration (episodes recognised, wrong movie match cleared, play state kept, manual movie match pinned), version 2 → 3 re-parse (release-folder episode, play count kept), current version not re-parsed |
| `tst_seriesgrouper` | Grouping by title/year and by TMDB id, yearless episodes, episode order (Specials last), show id propagation, "next up" edge cases |
| `tst_badgeclassifier` | Resolution classes incl. scope formats, codec/HDR/DV mapping, channel layouts, language normalisation |
| `tst_searchquery` | Every token kind, language names/codes, quoted text, drive name, online/offline |
| `tst_duplicatedetector` | Moved keeps id/tmdbId/tmdbShowId/addedAt, bitrate mismatch is not a move, renamed title/year drops an automatic match (movie and show) but keeps a manual one, duplicate groups, `library.json` round trip |
| `tst_libraryscanner` | Real temp files + fake reader: discovery, extension filter (0.7.2 defaults), disc folders skipped, unchanged reuse, update/remove, move detection, untouched offline entries, cancel, unchanged after a JSON round trip (regression), renamed folder + file updates the year and drops the old TMDB match (regression 0.6.8) |
| `tst_mediainforeader` | Loads the shipped `MediaInfo.dll` (copied into the build dir), version, missing file. With `MATRYOSHKA_TEST_MKV=<file>` it also reads a real MKV |
| `tst_playerprofile` | Exact MPC-HC and mpv command lines (defaults, all switches, `/close` only with `/play`, clamping, monitor), extra-argument splitting, settings round trip, play count persistence; `--start` (mpv only), `mpv-embedded` round trip, libmpv options (defaults, settings, `--flag`/`--no-flag`, user's value wins, ignored entries), `resume` round trip and kept on rescan |
| `tst_resumepolicy` | What position is kept (first minute, credits, 95 %, unknown length), offer rule, time format |
| `tst_libmpv` | Missing and invalid library reported without a crash; the DLL in the build folder loads (client API 2.x), skipped if it was not fetched |
| `tst_tmdbmatcher` | Normalisation (umlauts, punctuation, accents, &), remakes decided by year, ±1 year, rejection of similar-but-different titles, original title, cache round trip and refresh/expiry ages, TV search results (name / original_name / first_air_date) |
| `tst_tmdbservice` | Whole pipeline against a fake TMDB (`QTcpServer`): German title + English fallback plot, German poster preferred, textless backdrop, director/cast, files sharing one fetch, cache hit without request, not found after 2 searches, invalid key stops everything, 429 retry, key check, error texts without the key; TV: one search per show for all its files, seasons fetched, placeholder episode name filled from the fallback language, unknown season stored empty, cache reload, show and movie with the same id kept apart, fresh show needs no request, show not found |
| `tst_mpvipc` | `MpvIpcWatcher` against a fake mpv (`QLocalServer`): sends `observe_property vo-configured`, reports only on `true` and only once, retries until the channel exists; IPC argument only for mpv, the user's own wins; last `time-pos` and `duration` reported when mpv closes the channel |
| `tst_instancechannel` | Second start (on its own thread, like a process) hands over to the listening instance with and without `--mediacenter`; no instance → false; different data folders never meet; name independent of a trailing slash |

### 12.3 Icon
`resources/icons/matryoshka.svg` is the source. `matryoshka-iconbake` renders `resources/app.ico` (16–256 px, PNG entries) and `resources/icons/matryoshka.png` (256 px). Both outputs are committed.

### 12.4 Deployment
* Windows (available since M1): `scripts\deploy-windows.ps1` produces `deploy-win64\`. It runs a Release build and `windeployqt --release --compiler-runtime --qmldir qml` (Qt DLLs, QML modules, plugins and MinGW runtime), then copies the module's `MatryoshkaV2\qmldir` + `matryoshkav2.qmltypes` (required, otherwise `loadFromModule` fails silently) and the license files. The folder runs without Qt on PATH. Since M2 it also contains `MediaInfo.dll` and its license. Since 0.7.0 also `libmpv-2.dll` (~115 MB, not in git: `scripts\fetch-libmpv.ps1` downloads the pinned shinchiro build and checks its SHA-256; the deploy script calls it when the DLL is missing, CMake copies it into the build folder when present) and `LICENSES\mpv-NOTICE.txt`. Linux bundles Ubuntu's `libmpv.so.2` and its dependencies the same way as MediaInfo.
* Since M5 the folder also gets `README.txt` and `LICENSES\` (Qt LGPL notice, MediaInfo, miniz, fonts). From it the script builds the release packages in `dist\` (`-SkipPackages` leaves them out; `-DeployDir/-DistDir` package elsewhere, for test runs):
  * `MatryoshkaV2-<version>-win64.zip`: portable, with one top folder `MatryoshkaV2-<version>\` (made with Windows' `tar.exe`, because `Compress-Archive` fails on long paths).
  * `MatryoshkaV2-<version>-setup.exe`: Inno Setup 6 (`packaging\windows\matryoshkav2.iss`, fixed AppId). Per-user by default (`PrivilegesRequired=lowest`, "all users" selectable), Start-menu entry, optional desktop shortcuts ("MatryoshkaV2" and, since 0.6.13, "MatryoshkaV2 Media Center" with `--mediacenter`, no hotkey; independent tasks `desktopicon` / `desktopiconmc`), English/German, uninstaller. Since 0.6.12 a second Start-menu entry "MatryoshkaV2 Media Center" (`--mediacenter`, shortcut key Ctrl+Shift+F9 since 0.6.13, Ctrl+Alt+M before; task, on by default) for remote controls; Windows only runs shortcut keys of Start-menu and desktop shortcuts. The script is UTF-8 with BOM (German custom message). `[InstallDelete]` clears `qml\` and `MatryoshkaV2\` on updates. Since 0.6.18 the Finished page offers a restart (`NeedRestart()` in `[Code]`, custom `FinishedRestartLabel`) when the task `mediacenterkey` is selected, because Windows picks up the Start-menu hotkey only after a restart; "No" is preselected (`CurPageChanged`), never in silent installs (`WizardSilent`). With the restart choice shown, Inno hides the "Launch MatryoshkaV2" checkbox. The data folder is never touched.
  * Checked: silent install into a test folder, start without Qt on PATH (About shows the version), silent uninstall leaves no files and no registry entry.
  * Since 1.0.0 the packages (ZIP, installer with a Start-menu entry "MatryoshkaV2 User Guide", Linux bundle) contain `MatryoshkaV2-User-Guide.pdf`.
* **User guide** (1.0.0): `docs/user-guide/MatryoshkaV2-User-Guide.md` with screenshots in `docs/user-guide/images/` (taken from a scratch data folder with PrintWindow; posters from TMDB). `scripts\build-user-guide.ps1` makes the PDF: `scripts/user-guide-html.py` (Python-Markdown 3.7, pinned, in a venv under `build\guide-venv`) writes a print-styled HTML page (A4, a page break per chapter, image captions from the alt texts), and Edge headless prints it (`--print-to-pdf`, own profile). The PDF is committed, so packaging needs no Python.
* **Release workflow** (1.0.0): `.github/workflows/release.yml` on `windows-latest`, for `v*` tags or manually. aqtinstall puts Qt 6.10.2 MinGW, MinGW 13.1, CMake and Ninja into `C:\Qt` (cached), so the presets and `deploy-windows.ps1` run unchanged; Inno Setup from Chocolatey. Build, ctest (`windows-mingw` preset), packages, artifact `MatryoshkaV2-windows`. Code signing through SignPath Foundation in two stages (`MatryoshkaV2.exe` before packaging, then the installer) with `signpath/github-action-submit-signing-request@v1`; the signing steps run only when the repository variable `SIGNPATH_ORGANIZATION_ID` is set. Maintainer steps: `docs/signing.md`; the code signing policy is in `README.md`.
* **Linux** (`scripts\deploy-linux.ps1`, Docker Desktop): `docker/Dockerfile.linux` builds on Ubuntu 24.04 with Qt 6.10.2 from aqtinstall (Ubuntu's Qt 6.4 is too old) inside the container file system, runs all tests (`ctest --preset linux`), and runs `cmake --install`. On Linux, the install step includes Qt's `qt_generate_deploy_qml_app_script` (Qt libraries, plugins, QML modules, `qt.conf`). `docker/bundle-linux.sh` then:
  * removes the GTK 3 theme plugin (it would need the host's GTK)
  * adds the offscreen, minimal and Wayland platform plugins and their Qt libraries
  * copies `libmediainfo.so.0` (loaded at run time) and every library `ldd` reports, except an AppImage-style system list (glibc, libstdc++, GL/EGL, X11/xcb core, Wayland, fontconfig/freetype, ALSA)
  * sets `RUNPATH` `$ORIGIN` on every copied library that does not already use `$ORIGIN` (since 0.7.0 also on those with a system RUNPATH, e.g. libpulse → `/usr/lib/.../pulseaudio`, which otherwise misses `libpulsecommon`) and adds the launcher `matryoshkav2` (xcb by default), `install-desktop-entry.sh`, the icon, README and licenses.

  Result: `matryoshkav2-<version>-linux-x86_64.tar.gz` (≈ 56 MB, 162 libraries; since 0.7.0 ≈ 145 MB, 321 libraries, because libmpv brings FFmpeg and its codecs), exported as an archive only, because the folder holds symlinks that Windows cannot create without admin rights. `docker/verify-linux-package.sh` unpacks it in a clean `ubuntu:24.04` with typical desktop libraries (since 0.7.0 including ALSA, `libasound2t64`) and checks three things: no `not found` in `ldd`, a start with the offscreen platform, and a start under Xvfb with xcb. A screenshot under Xvfb showed the complete UI. Target: x86_64, glibc ≥ 2.39.

---

## 13. Architecture decisions
| # | Decision | Reason |
|---|---|---|
| AD-1 | Qt Quick/QML UI | Media Center mode needs a fluid, scalable, animated UI; also consistent with Topaz |
| AD-2 | Volume ID + relative path for all stored paths | Drive letters and mount points change; offline files must stay searchable |
| AD-3 | NTFS/FAT/exFAT IDs = Windows serial on both OSes | The same USB disk is recognised on Windows and Linux |
| AD-4 | Mapped network drives translated to UNC IDs | Z: and `\\nas\films` are the same source |
| AD-5 | "Full screen" = frameless window over the available area | Requirement: taskbar must stay accessible (no kiosk) |
| AD-6 | `AppConfig` keeps the whole JSON document | Forward compatibility; feature sections added per milestone |
| AD-7 | Core library free of QML, exposed via `QML_FOREIGN` | Unit-testable without a GUI |
| AD-8 | Volume probing on the thread pool, single flight; TCP host check before touching a network share (0.6.3) | Dead network shares can block for 20+ s. Only a host that answered before can be declared offline by the TCP check |
| AD-9 | mpv as the Linux player | MPC-HC is Windows-only; mpv has equivalent switches (decision 2026-10-18) |
| AD-10 | Movies only in v1 → series in M6 | Deferred on 2026-10-18; added in M6 (2026-10-22). The library stays a flat list of files: shows are derived (`SeriesGrouper`), so search, filters, duplicates and selection by file id keep working |
| AD-11 | Bundled fonts (SIL OFL) | Consistent look independent of installed fonts (Topaz never bundled them) |
| AD-12 | MediaInfoLib loaded at run time via `QLibrary`; official DLL 26.10 shipped (`third_party/mediainfo`), MPC-HC's copy as dev fallback | No SDK/import library at build time; the app degrades gracefully (files indexed without media info) if it is missing |
| AD-13 | Only the needed MediaInfo fields via `MediaInfo_Get`, parse speed configurable (default "normal") | Performance: about 0.1–0.4 s per file on a local SSD |
| AD-14 | Unchanged files (path + size + mtime in ms) are never re-read | Startup/auto scans of an unchanged library take about a second |
| AD-15 | Badges, languages and search keys derived once per row (`LibraryEntry`) | Filtering and sorting stay fast without re-deriving strings |
| AD-16 | Auto scan off by default ("manual"); "at startup + when a drive comes online" selectable | User decision 2026-10-18 |
| AD-17 | View mode is a setting from M2 on (`table`, later `grid` M4, `cards` version 2) | User decision 2026-10-18: switch views without rework |
| AD-18 | Moved/duplicate detection by size + overall bitrate + duration, no hashing | Spec: "use the file size … and maybe the exact bitrate (consider the performance)" |
| AD-19 | Player started as a child `QProcess`, released (not killed) when MatryoshkaV2 closes | Needed to notice the player's exit (restore the window) without ending playback on exit |
| AD-20 | A configured player path that does not exist is an error, never a silent fallback | Starting a different player than chosen would surprise the user |
| AD-21 | Media Center uses its own filter proxy (`onlineOnly`) and its own sort setting | Library and Media Center keep independent filters; offline titles never appear on the sofa |
| AD-22 | Generated posters (gradient + initial) until TMDB covers exist | The poster wall looks complete in M3; M4 only swaps the image |
| AD-23 | QML bindings depend on a model `revision` via an expression (`revision >= 0 ? … : …`), not a bare `revision;` statement | qmlcachegen may drop side-effect-free statements, silently removing the dependency (found in M3: the A–Z strip never updated) |
| AD-25 | TMDB data stored per movie (`tmdb/<id>.json`), files only keep `tmdbId` | One fetch serves all copies; refresh/expiry per movie; the library file stays small |
| AD-26 | Matching needs a known year to fit (±1) | Avoids remakes; unknown cases go to "Fix match" instead of a wrong poster |
| AD-27 | Manual matches (`tmdbManual`) are never overwritten automatically | The user's decision wins over heuristics |
| AD-28 | Expired data (> 180 days) is hidden, refresh after 150 days | TMDB terms: no cached data older than six months |
| AD-29 | Development overrides `MATRYOSHKA_DATA_DIR`, `MATRYOSHKA_TMDB_API_BASE` / `_IMAGE_BASE` | End-to-end tests with an isolated data folder and a local fake TMDB; unset = normal behaviour |
| AD-30 | Restore is staged and applied at the next start (restart), not live | No model needs a reload path; the running app cannot overwrite restored files; an interrupted restore is never half-applied |
| AD-31 | One backup format for both OSes (data-folder layout, volume IDs are OS-neutral) | Moving a library from Windows to Linux works with the same ZIP |
| AD-32 | Windows: portable ZIP + per-user Inno Setup installer from the same `deploy-win64` folder; uninstall never touches the data folder | User decision 2026-10-19; no admin rights needed; the library survives reinstalls |
| AD-33 | Linux: self-contained `.tar.gz` (Qt 6.10.2 + MediaInfoLib bundled) built and verified in Docker | User decision 2026-10-19; Ubuntu's Qt 6.4 is too old; one archive runs on glibc ≥ 2.39 distributions |
| AD-34 | IR remote support through key presses (FLIRC), no IR/HID code in the app | User request 2026-11-07. FLIRC works on Windows and Linux without drivers and stores its mapping on the dongle; the app only needs complete keyboard operation, which also helps keyboard users |
| AD-35 | Single instance via the existing `instance.lock` + `QLocalServer`; a second start hands over its arguments | User decision 2026-11-07 (remote hotkey pressed twice, two writers on `library.json`). The lock already decides who owns the data folder; the channel name is derived from the data folder, so test instances stay separate. Launching from the remote uses a Windows Start-menu hotkey instead of a resident key hook |
| AD-36 | Integrated player through libmpv's render API in a QML item (OpenGL), loaded at run time; the OpenGL scene graph only when that player is chosen (restart) | User decision 2026-11-18: own themed controls over the video, the remote keys as in the Media Center, works on Wayland (mpv's `wid` embedding does not, and no QML can be drawn over a native child window). Direct3D stays the default for everyone else, so the switch carries no risk for MPC-HC users |
| AD-37 | libmpv bundled (GPL build, MatryoshkaV2 is GPL-3), DLL fetched by script instead of committed | User decision 2026-11-18: works right after installing. The DLL exceeds GitHub's 100 MB file limit; the pinned URL + SHA-256 keep builds reproducible |
| AD-38 | Resume asks "Resume / Start over"; positions also from the external mpv (IPC), never from MPC-HC | User decision 2026-11-18. MPC-HC has its own position memory; a second one would conflict |
| AD-24 | Minimize when the player window is visible: MPC-HC by window enumeration, mpv via its IPC (`vo-configured`), 10 s fallback, instead of a fixed delay | User decision 2026-10-18. Start-up time varies (first start, network drive, renderer); a fixed delay is either too short (desktop flashes) or too long. IPC is the only route that also works on Wayland |

---

## 14. Risks and technical debt
| Risk | Impact | Mitigation |
|---|---|---|
| The same NAS reached under different host names (`nas`, `nas.local`, IP) gets different IDs | Folder counted twice / shown offline | Documented; possible "merge volumes" action later |
| A drive letter mapped to a sub-folder of a share (`Z:` = `\\nas\films\hd`) gets the ID `net:nas/films/hd` | Different ID than a folder added via the UNC root | Rare; documented |
| Two FAT disks with the same 32-bit serial | ID collision | Very unlikely; the user would see both as one drive |
| App exit while a network probe hangs | The exit waits for the thread pool | Accepted. The scanner thread is leaked rather than blocking or crashing |
| MediaInfo read hanging on a dead network share | Scan stalls until the OS times out; cancel takes effect after the current chunk | Network threads limited (default 2); cancel checked per chunk |
| `library.json` grows with the library (about 1.7 KB per file, 116 files ≈ 200 KB) | Slower load/save for very large libraries (50k files ≈ 85 MB) | Compact JSON, background save; `ILibraryStore` allows SQLite later |
| Wrong kind detected | A movie inside a "Season 01" folder, or a documentary with "S01E01" in its name | Fix Match with a kind (M6 step C) pins it (`typeManual`) |
| A scan running while a folder is re-mapped | The scan's file list (taken at its start) would bring back the old paths | Re-map… is disabled while any scan runs |
| Wake-on-LAN does not wake the machine | Packet sent, share stays offline | Needs WoL enabled on the target (BIOS/UEFI, network adapter, also from hibernation) and the same network segment; the dialog says so after 60 s. The MAC is editable for machines behind a router |
| MPC-HC single instance | Without "new window", a second movie is handed to the running MPC-HC and its process exits at once | Since 0.6.9 MatryoshkaV2 waits for that MPC-HC window to close (window enumeration by executable name), then comes back. An unrelated program with the same executable name would delay the restore |
| Ctrl+Shift+F9 taken by another program (Ctrl+Alt+M was: AltGr combinations, driver tools), or the hotkey shortcut missing (portable ZIP, task unchecked) | The remote's Home button does nothing | Documented in About › Remote control: create a shortcut with `--mediacenter` and any free shortcut key; FLIRC can send any combination |
| Media keys caught by another program (e.g. a music player's global media key hook) | Play/Pause on the poster wall does nothing | Enter + Play in the overlay always works; documented |
| TMDB matching misses unusual folder names | Wrong or missing posters | Year rule + "Fix match"; manual matches are kept |
| Large libraries: first match run needs many requests (≈ 3–5 per movie) | Takes minutes for thousands of movies | Runs in the background with progress and Stop; ≤ 4 parallel requests and 429 handling keep within TMDB's limits |
| API key stored in plain text in `config.json` | Readable by other local users of the same account | Personal, free key; documented |
| "Same monitor" index | MPC-HC `/monitor N` counts monitors in Windows order; MatryoshkaV2 uses Qt's screen order (normally identical) | Explicit monitor choice in Settings › Player |
| Linux build only in Docker, not on every change | Linux-only errors are found late (M5 found one: `networkId` did not normalise `\` on Linux) | All tests run in the Docker build; run `scripts\deploy-linux.ps1` before each release |
| Pinned libmpv build removed from GitHub (shinchiro keeps nightly releases only for a while) | `fetch-libmpv.ps1` fails on a fresh checkout | Keep a copy of the pinned archive; on failure pick a newer build, update URL + SHA-256 and the headers |
| Integrated player in full screen covers the whole monitor with an OpenGL window (Windows full-screen presentation) | PrintWindow screenshots show a stale frame, so automated tests cannot see the full-screen picture (geometry and keys were verified, the picture by eye only). Dialogs and the toast are QML items, not native windows, so they are not hidden by it | Test screenshots with the player windowed; check full screen by eye on the TV |
| Linux package not tested on a real desktop with mpv | Playback and window placement on Linux only proven in containers (Xvfb) | Test on a real Linux machine before 1.0.0 |

---

## 15. Change log
| Version | Date | Change |
|---|---|---|
| 0.1 | 2026-10-18 | M1 Foundation: project skeleton, theme, config, window logic, volume IDs, scan folders panel, settings (General), icon, tests |
| 0.2 | 2026-10-18 | M2 Scan & Library: MediaInfo reader (shipped DLL 26.10), scanner with progress/cancel, auto-scan option, library model/table/search/filters/details, badges, moved/duplicate detection, statistics, Settings › Scan & MediaInfo, view-mode setting; Windows deploy script ships MediaInfo |
| 0.3 | 2026-10-18 | M3 Playback & Media Center: MPC-HC / mpv launcher with configurable switches and auto-detection, Settings › Player with command preview, play count / last played, minimize while playing, Media Center poster wall with quality chips, sorting, A–Z strip and detail overlay, Play from Library mode (Enter, double-click, details pane) |
| 0.3.1 | 2026-10-18 | Minimize while playing waits for the player window (MPC-HC: window enumeration; mpv: IPC, also on Wayland; 10 s fallback). `MATRYOSHKA_DATA_DIR` override for isolated test runs. Media Center detail hides an empty "Audio" section |
| 0.4 | 2026-10-18 | M4 TMDB: client/matcher/service/cache, auto match after scans, 6-month refresh/expiry, posters + backdrops, TMDB titles in sorting and search, TMDB block in details pane and Media Center (plot, rating, genres, director, cast, backdrop), Fix Match dialog, Library poster grid, Settings › TMDB with attribution |
| 0.4.1 | 2026-10-19 | Minimize while playing no longer activates MatryoshkaV2 (`SW_SHOWMINNOACTIVE`), and MPC-HC is brought to the foreground afterwards, so a full-screen MPC-HC no longer drops to the taskbar |
| 0.4.2 | 2026-10-19 | Library selection stays in sync with the details pane while searching/filtering: rows are marked by file id instead of the ListView's current index (which shifted during batched filter changes), one selection owner for table and grid, first match is selected when the selection is filtered out |
| 0.5 | 2026-10-19 | M5 Finish: backup/restore (one ZIP, four selectable parts, restore applied at restart), About dialog with developers and TMDB notice, Settings › General data folder + reset, Settings › Backup & Restore, Windows portable ZIP + Inno Setup installer, Linux package built/tested/verified in Docker; `networkId` normalises `\` on Linux; tests made OS-neutral |
| 0.5.1 | 2026-10-22 | Media Center detail overlay: Play always stays inside the panel (only the middle part shrinks: plot shortened to the space left, max. 10 language chips + "+N", 2-line title/TMDB line/cast, clipped as a last resort; poster bounded by the window height). Clicks, hover and wheel no longer pass through the overlay to the poster wall |
| 0.6 | 2026-10-22 | M6 TV series, step A: episode detection (`TitleParser::parseEpisode`/`applyTo`), episode fields in `library.json` (format version 2, version 1 migrated on load), `SeriesGrouper`, Movies / Series switch in Library mode (Show / Ep. / Episode title columns, show → season → episode order), Mark watched / unwatched, movie/episode counts in folder rows and totals, `SegmentedControl` component; episodes are no longer TMDB-matched as movies and stay out of the Media Center movie wall. Library table column resizing reworked (splitter model, columns always fit; before, the column right of the handle changed and columns could fall off the right edge). Step B: Media Center Movies / Series switch, show wall (`SeriesModel`, `SeriesFilterProxy`, `SeriesCard`), show overlay with Continue, season tabs, Mark season watched and per-episode watched toggle + Play (`MediaCenterSeriesDetail`); `BigChip` moved to `components/`. Step C: TMDB TV (`TmdbShowCache` in `tmdb/tv/` + `covers/tv/`, `tmdbservice_tv.cpp`: one search per show, show details, one request per owned season, placeholder episode names and plots from the fallback language, new seasons completed after scans), show name/episode titles/posters/plots in Library and Media Center, Fix match with Movie / Series (whole show; switching the kind pins it), Not on TMDB for a show; Media Center episode list without scrollbar (edge fades); details button row wraps |
| 0.6.1 | 2026-10-24 | Re-map a scan folder to a new location (e.g. a local disk that is a network share on another PC): `VolumeRegistry::remapFolder`, `FolderRemap` (entries keep ids, plays, watched marks and TMDB matches; duplicates at the target merged), background pre-check of a few files with a confirmation if none is found, `library.json` saved at once, drive name carried over to a new drive |
| 0.6.2 | 2026-10-25 | Wake-on-LAN for network shares: `WakeOnLan` (magic packet, MAC parsing, ARP lookup on Windows/Linux), host table (`hosts`) in `volumes.json` with MAC learned while online or entered by hand, `WakeController` + `WakeDialog` (machine, share, IP, MAC, busy ring, progress, 60 s limit, Cancel, Try again), power button on offline network folder rows, "Wake <machine>" chips in the Media Center header |
| 0.6.3 | 2026-10-25 | Faster offline detection: configurable drive check interval `scan.pollSeconds` (2–30 s, default 5, was a fixed 10 s; Settings › Scan & MediaInfo › Drives), parallel TCP host check (1.5 s) before any file-system call on a network share, immediate probe on OS network changes (`QNetworkInformation`) |
| 0.6.4 | 2026-10-25 | About Qt page in the About dialog: Qt logo (`resources/logos/qt_logo.svg`, unchanged from the Qt 6.10 examples, BSD-3-Clause), runtime Qt version (`BuildInfo.qtRuntimeVersion`), Qt's licensing and trademark text with links to qt.io |
| 0.6.5 | 2026-10-25 | Wake chip in the Media Center at start-up: `FoldersModel` sets `firstProbeDone` before emitting `statusChanged` (the chips were hidden until the second probe), and machines that answered the TCP check are remembered in `volumes.json` (`hosts.<name>.portCheck`), so a machine asleep at start-up is reported offline after ~1.5 s instead of after the 20–60 s SMB timeout 
| 0.6.6 | 2026-10-25 | Media Center header fits every window: one or two rows depending on the space, `ChipScroller` component (horizontal scrolling with wheel/drag as a last resort), Wake chips sorted; before, a wide header (Windows scaling, large font, several Wake chips) pushed "Last played" and the A–Z strip off the right edge |
| 0.6.7 | 2026-10-27 | Card list view mode in Library mode (`LibraryCardList`, `LibraryCard`, icon `cards.svg`): one wide card per movie with poster thumbnail, title + year, quality badges, and aligned columns for audio (up to 4 codes), subtitles (fill the free space), length, size and drive; tested at 1920×1080 with font scale 1.0–1.6; same selection model and keyboard navigation as the table; series stay a table |
| 0.6.8 | 2026-10-27 | Renamed folder/file updates title and year (reported 2026-10-27): a moved file whose parsed title/year/kind changed drops its automatic TMDB match (`MediaFile::dropStaleTmdbMatch`, called by `DuplicateDetector::matchMoved`) and is matched again after the scan; before, the match made from the old name was carried over and its title/year were shown. Manual matches stay; id, play history and `addedAt` stay |
| 0.6.9 | 2026-10-27 | Back after playback (reported 2026-10-27): quitting MPC-HC within 5 s left MatryoshkaV2 minimized for good (the 5-second hand-over rule). MPC-HC now: restore when no window of the player is left, otherwise wait until the taken-over instance closes (`PlayerController::playbackFinished` replaces `playerExited(seconds)`, `PlayerWindow::exists`); the minimize watch stops when the player quits early; `WindowHelper::restoreToForeground` un-minimizes with Win32 and lifts the foreground lock. Verified with a stand-in player (3 s / 10 s, full screen / windowed, hand-over) |
| 0.6.10 | 2026-11-07 | Click through the About dialog (reported 2026-11-07): a click on the TMDB logo also selected the movie behind the dialog, because a `TapHandler` only grabs passively. The TMDB logo (`TmdbAttribution`) and the About links are `MouseArea`s now, and `ThemedPopup`'s background ends every press inside a dialog. Reproduced and verified in a scratch instance |
| 0.6.11 | 2026-11-07 | Keyboard / IR remote (FLIRC) in the Media Center (requested 2026-11-07): poster wall keys in `MediaCenterView.wallKey` (arrows, Page Up/Down, Home/End, Enter, Media Play/Pause, Tab Movies/Series, F3 sort, letters/digits = A–Z filter, Backspace/Esc), focus frame `keyFocus` on the cards shown only after a key, first key only reveals the frame; movie overlay Enter/Play/Back/Esc with a focus ring (`Theme.focusRing`, `focusRingWidth`); show overlay cursor over Continue and the episodes, season keys, W = watched. About › Remote control (`RemoteKeysPage.qml`): FLIRC key table, wider page, scrolls with the keys; Shift+F1 |
| 0.6.12 | 2026-11-07 | Start from the remote: single instance (`InstanceChannel`: local socket next to `instance.lock`; a second start hands over and exits, the running one comes to the front), `--mediacenter` (Media Center in full screen), installer Start-menu entry "MatryoshkaV2 Media Center" with shortcut key Ctrl+Alt+M (task), `tst_instancechannel`. Verified: second start with `--mediacenter` exits and the first switches to Media Center full screen |
| 0.6.13 | 2026-11-08 | Remote test feedback (2026-11-08): separate Play and Pause buttons (RC6 via FLIRC) arrive as `WM_APPCOMMAND` only, which Qt drops: new `MediaKeyFilter` (native event filter) delivers them as key events; Play also accepts `Qt::Key_Play`. Key map: Play, Pause and Play/Pause rows. Key test at the top of About › Remote control (OK or click; shows `WindowHelper::keyName`, takes every key incl. the dialog's shortcuts; Esc or 10 s idle end it). Start-menu hotkey Ctrl+Alt+M → Ctrl+Shift+F9 (Ctrl+Alt+M did nothing on the Media Center PC; Ctrl+Shift+F9 tested there). TV-style areas in the Media Center (header and A–Z strip reachable with the arrows, Tab cycles them; Yellow = Tab = next area). Library: arrow keys in the poster grid, and switching to Library mode focuses the visible list (table, grid or cards). Key map row Alt+F4 = close (Windows, confirmed by the user on the Media Center PC). Installer: separate desktop shortcut option for "MatryoshkaV2 Media Center". Gear icon redrawn (no third-party artwork), Settings before About in the top bar. Verified: app commands 46/47/14/13 reach the key test, Play on a poster starts playback; header (Movies → 4K, OK filters; Series), strip (Tab, Down, OK = A) and Right from the last column driven by posted keys |
| 0.6.14 | 2026-11-08 | Key map trimmed (FLIRC feedback, 2026-11-08): rows Exit, Info, Menu, Fast forward / Rewind, Volume, Channel removed (Esc, F1, F11, Page Up/Down still work; listed in the keyboard note). Second FLIRC key per button: Play and Pause = Ctrl+P (plays in the Media Center through `WindowHelper::isPlayKey`), Stop = Ctrl+Shift+% (player only). Verified: build, 19/19 tests, Media Play on a poster still plays; Ctrl+P not driven by a posted message (no Ctrl state), logic shared with the media keys |
| 0.6.15 | 2026-11-08 | Pointer hides while the remote is in charge (requested 2026-11-08): new `PointerHider` (3 s idle or a key press → no pointer, hover cleared; mouse movement brings it back), whole app. Verified in a scratch instance: hover ring on a poster gone after 3 s, arrow keys show only the key frame, a mouse move hovers again and resets the key frame |
| 0.6.16 | 2026-11-08 | Season choice with the remote (reported 2026-11-08: no way to change the season after the Channel row left the key map): the season chips of `MediaCenterSeriesDetail` are an area of their own (`seasonsFocus`, `seasonRing`). Tab (Yellow) jumps there and back; Up/Down pass through it (it sits between Continue and the episodes); Left/Right move the ring and show the season at once, OK goes to its first episode or toggles "Mark season watched". Key map: Yellow row. Verified with posted keys: Tab → ring on Season 1, Right → Season 2 shown, OK → S02E01, Up → back to the chips. Rings made identical: `BigChip`, `SegmentedControl` and the episode rows use `Theme.focusRing` with `Theme.focusRingWidth` like the posters and Continue (the episode row had a thin `Theme.primary` border); only the small A–Z cells keep `focusRingWidthSm` |
| 0.6.17 | 2026-11-08 | Stop key: second FLIRC key Ctrl+Shift+% → Ctrl+Shift+S (the RC6 / Windows Media Center default Ctrl+Shift+% cannot be assigned in MPC-HC with a Swiss German keyboard). Key map text only; MatryoshkaV2 itself does nothing on Stop |
| 0.6.18 | 2026-11-08 | Installer: restart offer on the last page (requested 2026-11-08: the remote hotkey worked only after a reboot). `NeedRestart()` when the Ctrl+Shift+F9 Start-menu entry is installed, "No" preselected, never silent; English/German text explains why. Verified: ISCC compiles (test output in `buildpkgtest`); not run, since a real installation with the same AppId exists on this PC |
| 0.6.19 | 2026-11-19 | Taskbar in full screen (requested 2026-11-18): Settings › General › "Keep the taskbar visible in full screen" (`general.fullscreenKeepTaskbar`, default on; off = whole screen geometry), applied at once, reset by "Reset all settings". Verified in a scratch instance: 2560×1392 (work area) ↔ 2560×1440 when toggled in full screen |
| 0.7.0 | 2026-11-19 | Integrated mpv + resume (requested 2026-11-18): third player kind `mpv-embedded` (`LibMpv` run-time loader with vendored headers, `MpvItem` render-API item, `PlayerView.qml` controls and remote keys, OpenGL scene graph chosen in `main.cpp`, "Restart now" in Settings › Player via `BackupRestoreController::restart`); resume for both mpv kinds (`ResumePolicy`, `MediaFile::resumeMs` → `resume`, `ResumeDialog.qml`, `MpvIpcWatcher` position + `--start`, progress bars on posters, cards and episode rows); `scripts/fetch-libmpv.ps1`, libmpv in the Windows and Linux packages; player icons. Verified in a scratch instance with a generated 5-min clip: playback in the window, stop at 2:32 stored, "Resume at 2:32" resumes there, Start over + early stop clears it, progress bar on the Media Center poster, player full screen covers 2560×1440. Not verified: external mpv end-to-end (no mpv.exe on this PC; covered by `tst_mpvipc`), Linux build (Docker not running) |
| 0.7.1 | 2026-11-30 | Audio & Video settings (requested 2026-11-30: the integrated mpv sent only 48 kHz LPCM to the receiver and sounded quieter than MPC-HC, which bitstreams DTS). New page Settings › Audio & Video (`AudioVideoSettingsPage.qml`) with passthrough as the default (AC3, E-AC3, DTS, DTS-HD, TrueHD), exclusive mode on, device list (`LibMpv::audioDevices`), speakers, audio delay, hardware decoding, scaling, deband, deinterlace; `PlayerProfile::avOptions` for both mpv kinds (command preview shows them). Fix: the integrated player now applies changed options before every movie (`MpvItem::applyOptions` + `ao-reload`), not only at its first start. Player bar shows "<format> → receiver" instead of the volume slider during passthrough. Verified: 21/21 tests (new `avOptions*`, `avSettingsRoundTrip`); scratch instance: page for MPC-HC (hint) and mpv, devices listed, choices stored in `config.json`, command preview `--audio-spdif=… --audio-exclusive=yes --audio-channels=7.1,5.1,stereo --hwdec=no`; a throwaway program against the bundled libmpv accepted every option before and after `mpv_initialize`, and `ao-reload`. Not verified: bitstream to a real receiver (to be done by the user), Linux build |
| 0.7.2 | 2026-11-30 | More file formats (requested 2026-11-30): `scan.extensions` defaults to mkv, mp4, m4v, m2ts, mts, ts, webm (`defaultScanExtensions()`, also the fallback for an empty list); Settings › Scan › File types as chips per container (MKV, MP4, Blu-ray (M2TS), TS recordings, WebM, AVI, MOV) plus "More extensions" for anything else; files below `BDMV` / `VIDEO_TS` are skipped (`LibraryScanner::isInsideDiscFolder`). Passthrough label in the integrated player no longer cut off ("Dolby Digital Plus → receiver"; at least the slider's width, grows into the spacer). Fixes: a JS array from QML reached `AppConfig::setSectionValue` as `QJSValue` and was stored as `null` (now unwrapped to a list; the old extensions text field had the same problem); the auto-scan and MediaInfo radios on the Scan page formed one exclusive group, so one of them always showed no choice (now two `ButtonGroup`s). Verified: 21/21 tests (`extensionFilter` updated, new `skipsDiscFolders`); scratch instance with libmpv-encoded clips: mkv, mp4, m2ts, ts and webm scanned with title, year, length, codecs and audio, a `BDMV/STREAM/00001.m2ts` and the `.avi` skipped; AVI on + MP4 off stored in `config.json` and the next scan followed it. Not verified: the label during a real passthrough (layout only), Linux build |
| 0.7.3 | 2026-11-30 | Passthrough details (requested 2026-11-30): the player bar shows what goes to the receiver in full, e.g. "DTS-HD Master Audio 5.1 · 2304 kbps → receiver" / "Dolby Digital Plus with Dolby Atmos 5.1 · 768 kbps". Data: the library's MediaInfo audio track (`Format_Commercial_IfAny`, channels, bitrate) at mpv's audio track `index` (`MpvItem::setTracks`, same stream order); used only if it is of the same family as mpv's `audio-out-params/format` (DTS-HD with only DTS passed shows "DTS core"); fallback mpv `codec-profile` + `demux-channels`. `PlayerView.library` (from `Main.qml`), `passthroughText()`. Audio bitrates everywhere in kbps (`Theme.formatAudioBitRate`, details pane); video/overall stay Mb/s. Verified: 21/21 tests; scratch instance: details pane "192 kbps", label "Dolby Digital Plus 2.0 · 192 kbps → receiver" with a temporary passthrough override (this PC's default output in shared mode does not take a bitstream), removed afterwards. Not verified: a real bitstream on the receiver |
| 0.7.4 | 2026-12-02 | Integrated player hang after ~15 min (reported 2026-12-02 on the Media Center PC: screen black, then MatryoshkaV2 unresponsive, power button needed). Cause: nothing kept the display awake (libmpv with `vo=libmpv` does not, unlike MPC-HC / stand-alone mpv), so Windows switched it off after its default 15 min, and the OpenGL player got stuck with the display off. Fixes: `DisplayKeepAwake` while playing (not while paused); render with `MPV_RENDER_PARAM_BLOCK_FOR_TARGET_TIME = 0`; mpv log `logs/mpv-embedded.log` in the data folder (`log-file`, first option so extra arguments can override; ~90 KB at start, almost nothing during playback). Tried and dropped: `mpv_render_context_update` before each render (mpv then skipped drawing: black picture). Verified: 21/21 tests; scratch instance with `CallNtPowerInformation(SystemExecutionState)`: 0x3 (display + system) while playing, 0 when paused, stopped and idle; picture renders; log written. Not verified: the 15-min case itself (user's decision: not on the dev PC), Linux build (D-Bus part) |
| 0.7.5 | 2026-12-05 | Survive "display off" while idle (reported 2026-12-04 on the Media Center PC: after a movie MatryoshkaV2 stayed in the Media Center, Windows switched the display off, and afterwards MatryoshkaV2 and Windows were frozen). Setup: Intel graphics, HDMI through an AV receiver (the screen can disappear with the display), OpenGL scene graph for `mpv-embedded`. Fixes: mpv (render context, hardware decoder, audio output) is released after every movie (`MpvSurface` child deleted, see `MpvItem`); while the display is off MatryoshkaV2 waits minimized so nothing is drawn (`DisplayKeepAwake::displayOn`, `Main.qml`); app log `logs/matryoshka.log` (`AppLog`). Verified: 21/21 tests; scratch instance: two movies in a row start, play and release mpv (render context freed, then mpv destroyed), slider volume carried to the second movie; power notification received at start (state 1); simulated off/on minimizes and restores the window. Not verified: real display-off on the Media Center PC (user tests), Linux build. Seen on the dev PC only: with passthrough on and a device that rejects the bitstream (AC3 1.0 test clip), mpv falls back to PCM and stays on the first frame; already so in 0.7.4 |
| 0.7.6 | 2026-12-06 | Remote in the Library (requested 2026-12-06): Tab / Shift+Tab (remote: Yellow) on the list (table, grid, cards) moves the focus to "Scan all" (`LibraryView.focusScanAll`, `Keys.onTabPressed` on the list instances) instead of Qt's focus chain, which got lost in search field and chips without a visible focus. The button shows the remote ring (`ThemedButton.keyFocus`, `focusPolicy: Qt.NoFocus`, so clicks never leave a ring); OK / Space scans, Tab / Down / Back return to the list (`LibraryToolbar.leaveRequested` → `focusList`), also so the focus is not lost when the button turns disabled while scanning. While a scan runs, Tab stays on the list. About › Remote control lists it. Verified: 21/21 tests; scratch instance with keys posted to the app window: table, grid and cards: Tab shows the ring, OK scans (toast) and Down then moves the selection, Tab back returns to browsing |
| 1.0.0 | 2026-12-06 | First public release. Version 1.0.0 in `CMakeLists.txt`. User guide `docs/user-guide/MatryoshkaV2-User-Guide.md` (15 chapters, 24 screenshots from a scratch library with real movies and series and TMDB posters) and its PDF (`scripts\build-user-guide.ps1`: Python-Markdown in a venv + Edge headless), shipped in the ZIP, the installer (Start-menu entry "MatryoshkaV2 User Guide") and the Linux bundle; `docs/user-guide-pending.md` retired. `README.md` (project page) with features, downloads, build notes, the SignPath code signing policy and privacy policy; `docs/signing.md` with the maintainer steps; `.github/workflows/release.yml` (Windows build, tests, packages; SignPath signing of the exe and the installer once the repository variables are set). Package READMEs: movies and series, integrated player, user guide, libmpv/FFmpeg license. Parser fix found while taking the screenshots: an episode in its own release folder with an obfuscated file name (`ZeroZeroZero.S01E01.Der.Deal…-PL3X\pl3x-zerozerozero.s01e01-1080p.mkv`) became the show "pl3x-zerozerozero"; the release folder (and a `Title (Year)` folder above it) now gives the show and the episode title. `library.json` format 3: loading version 2 re-parses every file once, so existing libraries are fixed without a rescan. 21 test programs green (new cases in `tst_titleparser`, `tst_librarystore`). |
