# MatryoshkaV2 User Guide

Version 1.0.0 · Windows 10/11 and Linux

MatryoshkaV2 keeps track of your movies and TV series on local disks, USB drives and network shares, even when a drive is unplugged. It has two faces:

* **Library mode** is for the desk, with keyboard and mouse: scan folders, search, filters and every technical detail of a file.
* **Media Center mode** is for the sofa: a poster wall that works with the mouse, the keyboard or a TV remote control.

Movies play in MPC-HC, in mpv, or directly inside MatryoshkaV2 with the integrated mpv player, which sends the sound untouched to your AV receiver.

## Contents

1. [Installing](#1-installing)
2. [First start](#2-first-start)
3. [Scan folders](#3-scan-folders)
4. [Scanning](#4-scanning)
5. [The Library](#5-the-library)
6. [TV series](#6-tv-series)
7. [Posters and details from TMDB](#7-posters-and-details-from-tmdb)
8. [The Media Center](#8-the-media-center)
9. [Playing movies](#9-playing-movies)
10. [Sound and picture](#10-sound-and-picture)
11. [Remote control](#11-remote-control)
12. [Backup and restore](#12-backup-and-restore)
13. [Settings reference](#13-settings-reference)
14. [Data folder, logs and troubleshooting](#14-data-folder-logs-and-troubleshooting)
15. [License and credits](#15-license-and-credits)

## 1. Installing

### Windows

Download one of the two packages from the project's GitHub releases page:

* **`MatryoshkaV2-1.0.0-setup.exe`** – the installer. It installs for the current user without admin rights ("for all users" can be chosen) and adds a Start menu entry and an uninstaller. Optional extras:
  * Desktop shortcut **MatryoshkaV2** (starts in the mode chosen in the settings).
  * Desktop shortcut **MatryoshkaV2 Media Center** (Media Center in full screen).
  * Start menu entry **MatryoshkaV2 Media Center** with the shortcut key **Ctrl+Shift+F9**, for a remote control (on by default). Windows picks up the shortcut key only after a restart, so the last page offers to restart; "No, I will restart later" is preselected.
* **`MatryoshkaV2-1.0.0-win64.zip`** – the portable version. Unzip it anywhere and start `MatryoshkaV2.exe`.

Both use the same data folder, so you can switch between them. Uninstalling never deletes your library or settings. Installing a newer version over an older one keeps everything.

> **Windows SmartScreen and Defender.** Version 1.0.0 is not code-signed yet. Windows may show "Windows protected your PC": click **More info › Run anyway**. Rarely, Microsoft Defender's machine-learning detection flags a new unsigned build by mistake; if that happens, restore the file from Defender's protection history or exclude the install folder. Signed builds are planned (see the README).

MediaInfo (for reading the files) and mpv (for the integrated player) are included.

### Linux

Download **`matryoshkav2-1.0.0-linux-x86_64.tar.gz`**, unpack it and run `./matryoshkav2` in the unpacked folder. `./install-desktop-entry.sh` adds a menu entry. The package needs glibc 2.39 or newer: Ubuntu 24.04, Linux Mint 22, Debian 13, Fedora 40 or newer. For playback with the external player, install mpv from your distribution; the integrated player is included.

## 2. First start

![The first start: no scan folders yet](images/01-first-start.png)

MatryoshkaV2 opens in **Library mode**. The top bar holds:

* The switch **Library** (Ctrl+1) | **Media Center** (Ctrl+2).
* The gear for **Settings** (Ctrl+,), ⓘ for **About** (F1), and the full-screen button (**F11**).

MatryoshkaV2 starts in full screen when the display has at least 1920×1080 (Settings › General); smaller displays start in a window. Full screen leaves the taskbar visible unless you switch that off. The window size and position and the widths of the panels are remembered, separately for window and full screen.

Only one MatryoshkaV2 runs at a time: starting it again brings the open window to the front.

## 3. Scan folders

![Two scan folders on a drive named "Movie disk"](images/02-scan-folders.png)

The left panel of Library mode lists the folders that contain your movies and series.

* **Add folder…** opens a folder picker. Local disks, USB drives and network shares (UNC paths such as `\\nas\movies` or mapped drive letters) all work. A folder inside another scan folder is refused; adding a parent folder replaces the sub-folders it contains.
* Each row shows a green (online) or red (offline) dot, the drive name, the path, the free space, and how many movies and episodes the folder holds.
* **Drives are recognised by their ID, not by their letter.** A USB disk that comes back as F: instead of E: is still the same drive. The movies of an offline drive stay in the library, dimmed, so you can still search them and see on which disk a movie is.
* Hover a row for its actions:
  * **Rename drive** gives the drive a friendly name, such as "Black WD 4TB". It shows everywhere instead of the volume label.
  * **Rescan** scans just this folder.
  * **Re-map…** points the folder to a new location (see below).
  * **Wake** (power button, offline network shares only) wakes the sleeping machine (see below).
  * **Remove folder** removes the folder and its entries from the library. The files on the drive are never touched.
* The status of all drives is checked every few seconds (Settings › Scan & MediaInfo › Drives); the refresh button at the top checks at once. A network share whose machine goes away is shown offline within about 2 seconds of the next check.
* The card at the bottom shows the totals: movies, episodes, online, offline and total size.

### Re-map a scan folder

Use this when a folder has moved, or is reached differently on this computer: for example, the movies are on a local disk `D:\Movies` on one PC, but on the Media Center PC the same disk is the network share `\\pc\movies`. The folder then shows as offline.

Hover the row, click **Re-map…** and choose the new location. MatryoshkaV2 first looks for a few of the folder's files there and asks before going on if none is found. All movies and episodes keep their play counts, watched marks, TMDB matches and posters, and nothing is scanned again. If the new location was already a scan folder, both are merged.

### Wake a network drive (Wake-on-LAN)

When the computer that provides your network shares sleeps or is hibernated, its folders show as offline. Wake it from:

* **Library mode:** the power button on the offline folder row.
* **Media Center:** the **Wake <machine>** button next to Movies | Series.

The dialog shows the machine, its IP and MAC address and counts the seconds. It closes by itself as soon as the share answers, and waits at most 60 seconds; **Cancel** stops it. MatryoshkaV2 learns the MAC address while the share is online. If it is missing, type it in once (from your router, or `ipconfig /all` on that machine). If nothing happens, check that Wake-on-LAN is enabled on the machine (BIOS/UEFI and network adapter) and that it is in the same network.

## 4. Scanning

**Scan all** (toolbar or **F5**) reads every online scan folder. A bar under the toolbar shows the progress, first "Looking for movies…", then "Reading media info… x of y". **Cancel** stops the scan and leaves the library unchanged.

![Reading media info during a scan](images/03-scan-progress.png)

* Only new or changed files are read again, so a repeated scan is quick. Offline drives are never scanned.
* **Automatic scan** (Settings › Scan & MediaInfo): *Manual* (default) or *At startup and whenever a drive comes online*.
* **File types:** MKV, MP4/M4V, M2TS/MTS, TS and WebM by default; AVI and MOV can be switched on, and **More extensions** takes anything else (e.g. `mpg, wmv`).
* **Blu-ray and DVD folders** (`BDMV`, `VIDEO_TS`) are skipped, because they hold menus and extras as numbered files. Remux the main movie into one file to have it in the library. ISO images are not supported.
* **Titles** come from the folder name, "Title (Year)" works best: `Inception (2010)\Inception.mkv`. To fix a wrong title or year, rename the folder or file and rescan: MatryoshkaV2 recognises the movie, takes the new name and looks it up on TMDB again. Play count and date added are kept.
* **Moved files and duplicates:** a file moved to another folder is recognised on the next scan and keeps its history. Files with the same size, bitrate and length are marked as duplicates (⧉).

## 5. The Library

![Library mode: scan folders, the movie table and the details pane](images/04-library-table.png)

The middle of Library mode lists your movies; the **Movies | Series** switch at the left of the toolbar changes to the episodes. Three view buttons next to the search field choose how movies are shown:

* **Table** (above): online dot, title, year, quality, codec (with HDR/DV badge), audio and subtitle languages, length, size and drive. Click a column header to sort, again to reverse. Drag the line between two headers to change a column's width.
* **Poster grid:** the TMDB posters, or a generated poster (colour and initial) for movies without one.
* **Card list:** one wide card per movie with a small poster, badges and aligned columns for audio, subtitles, length, size and drive.

![Poster grid](images/05-library-grid.jpg)

![Card list](images/06-library-cards.png)

Click selects a movie, double-click or **Enter** plays it. The arrow keys, Page Up/Down, Home and End move the selection in all three views.

### Search and filters

The search field (**Ctrl+F**) takes free text: title, year, file or folder name, drive name, and with TMDB also genres, directors and actors (`pacino`, `thriller`). Keywords narrow it down, and everything combines:

| Keyword | Finds |
|---|---|
| `4k`, `1080p`, `720p`, `sd` | Resolution |
| `hevc`, `h264`, `av1`, `hdr`, `dv` | Video codec, HDR, Dolby Vision |
| `audio:de`, `audio:german`, `sub:en` | Audio or subtitle language |
| `online`, `offline` | Drive status |
| `dup` | Duplicates |
| `year:2023` | Year |

The chips under the search field filter by quality, codec, HDR and online only; a **Duplicates** chip appears when the library has duplicates.

![Search for Japanese audio, plus the 1080p chip](images/07-library-search.png)

The selected movie stays selected while it matches; if a filter hides it, the first match is selected, so the details always belong to a listed movie.

### The details pane

The right pane shows the selected movie: title, year and badges, where the file is (also for an offline drive: "On 'Black WD 4TB' (offline)"), **Play**, **Fix match…** and a **TMDB ↗** link. Below, with TMDB: poster, tagline, rating, genres, runtime, director, plot and cast. Then the technical details: video (resolution, codec, bit depth, frame rate, aspect ratio, bitrate), every audio track (language, format, channels, bitrate, default), all subtitles (forced ones marked), file size, length, file name and date added, plus other copies of the same movie.

### "Scan all" with the remote

In the Library, **Tab** (remote: Yellow) moves from the list to **Scan all**, which shows a white ring. **OK** starts the scan and the keys return to the list; Tab, Down or Back return without scanning. Up/Down keep browsing the list, and the details pane follows.

![The ring on "Scan all"](images/10-library-scan-all-remote.png)

## 6. TV series

Episodes are recognised automatically on every scan. A file is an episode if:

* its name contains `S01E02`, `s1e2`, `S01E01E02` (two episodes in one file) or `1x02`, or
* it lies in a season folder: `Season 01`, `Staffel 1`, `Saison 3` or `Specials`. There a number is enough: `05 - Title.mkv`, `E05`, `Folge 5`.

The show name comes from the folder above the season folder (`Dark (2017)\Season 01\…` → *Dark*, 2017), or from the file name before `S01E02`. An episode in its own release folder (`Show.S01E02.Title.1080p-GROUP\grp-show.s01e02.mkv`) takes the show and episode title from that folder. Everything else is a movie.

![Library mode, Series](images/08-library-series.png)

In Library mode, **Series** shows all episodes as a table with Show, Ep. (✓ = watched) and Episode title, sorted by show, season and episode. Search works as for movies, e.g. `fargo s02`. The details of an episode have **Mark watched / unwatched**.

Series get their poster wall in the Media Center (see [chapter 8](#8-the-media-center)).

## 7. Posters and details from TMDB

MatryoshkaV2 can load posters, plots, cast and episode titles from The Movie Database (TMDB). You need a free personal API key:

1. Create an account on themoviedb.org and request a key under **Settings › API** (non-commercial use is free).
2. In **Settings › TMDB**, switch on "Load posters, plot and cast from TMDB", paste the key (the "API key" or the "API read access token" both work) and click **Test key**.
3. Choose the preferred language (e.g. `de-DE`), the fallback language (`en-US`) and the region. Missing texts come from the fallback language.

New movies are matched automatically after each scan by their "Title (Year)". Umlauts written as ae/oe/ue still match, and the year must fit (±1), so a remake is never taken for the original. Each show is matched once for all its episodes, and new seasons are completed automatically. Posters and texts are stored locally, so they show while a drive is offline. As TMDB's terms require, data is refreshed after five months.

### Fix match

When a movie got no match or the wrong one, select it and click **Fix match…** in the details pane.

![Fix match: choose the right movie](images/09-fix-match.png)

The search is pre-filled with title and year. **Use this** sets the movie; **Not on TMDB** stops automatic matching for the file. A manual choice is never changed by automatic matching, also not after a rename. For an episode, Fix match searches TV shows and applies the choice to the whole show. The **Movie | Series** switch also corrects a wrong detection: choosing a show for a "movie" turns it into an episode, and the other way round.

## 8. The Media Center

![The Media Center: movies on connected drives](images/11-mediacenter-movies.jpg)

The Media Center shows only what is ready to play: movies and shows on connected drives, as a poster wall.

* **Movies | Series** switches between movies and shows.
* The quality chips (All, 4K, 1080p, 720p, HDR) filter; **A–Z**, **Newest**, **Year** and **Last played** sort.
* The **A–Z strip** on the right shows one letter; dimmed letters have no titles, **All** resets.
* A thin bar under a poster shows how far you got in a movie you stopped partway.

Click a poster for its details: poster, year, length, size, badges, audio and subtitle languages, rating, genres, director, plot and cast, with the backdrop as a faded background. **Play** starts the movie. Close the details with ✕, a click outside, the right mouse button, Backspace or Esc.

![Movie details in the Media Center](images/12-mediacenter-detail.jpg)

### Series

![Shows, with the number of unwatched episodes](images/13-mediacenter-series.jpg)

Each show has one poster; the badge counts the unwatched episodes, or shows ✓ when all are watched. Click a show to open it:

* **Continue: S02E05** plays the next unwatched episode (before the first one it reads **Play S01E01**).
* Season tabs, and **Mark season watched / unwatched**.
* The episode list: ✓ marks one episode watched or unwatched, **▶ Play** plays it. Episodes on disconnected drives are dimmed.

![A show with its seasons and episodes](images/14-mediacenter-show.jpg)

## 9. Playing movies

* **Library mode:** double-click a row, press Enter, or click **Play** in the details pane.
* **Media Center:** open a poster and click **Play**, or press the remote's Play button on a poster.
* Movies on offline drives cannot be played; a message names the drive.

MatryoshkaV2 counts how often each movie was played and when. Choose the player in **Settings › Player**:

* **MPC-HC** (Windows) – found automatically, or choose the program with **Browse…**. MatryoshkaV2 minimizes while MPC-HC plays and comes back when you close it.
* **mpv** (Linux, also available for Windows) – the external mpv.
* **mpv integrated** – plays inside the MatryoshkaV2 window; nothing else needs to be installed. MatryoshkaV2 restarts once after you choose it (it switches its graphics), and again when you switch back.

Further options: full screen, close the player when the movie ends, start muted, monitor, volume, preferred audio and subtitle languages, and extra arguments with a live command-line preview.

### The integrated player

![The integrated player with its controls (test pattern)](images/15-player.jpg)

While a movie plays, the controls appear at the bottom and fade out after 3 seconds: the seek bar, 10 s back and forward, Play/Pause, Stop, audio track, subtitles and volume. Moving the mouse or pressing a key shows them again.

| Key / remote | Action |
|---|---|
| OK, Space, Play/Pause, Ctrl+P | Pause and resume |
| Left / Right | 10 seconds back / forward |
| Up / Down | 1 minute forward / back |
| Tab (Yellow) | Next audio track |
| F3 (Blue) | Next subtitles (also "off") |
| M | Mute |
| Back, Esc, Stop, Ctrl+Shift+S | Stop |

A click pauses, a right click stops. While the integrated player plays, the display stays on; while paused, the usual power settings apply.

### Continue watching

When a movie played with mpv (integrated or external) is stopped partway, MatryoshkaV2 remembers the position. The next **Play** asks:

![Resume or start over](images/16-resume.png)

Left/Right choose, OK confirms, Back cancels. Nothing is remembered in the first minute or in the last 2 minutes (the closing credits). Mark watched / unwatched clears the position. MPC-HC can remember positions by itself, in its own options.

## 10. Sound and picture

**Settings › Audio & Video** applies to both mpv players. With MPC-HC selected, the page points to MPC-HC's own setting (LAV Audio › Bitstreaming).

![Settings › Audio & Video](images/20-settings-audio-video.png)

* **Passthrough to the receiver (untouched)**, the default: Dolby Digital, Dolby Digital Plus, DTS, DTS-HD MA / DTS:X and Dolby TrueHD / Atmos go to the AV receiver as they are; the receiver shows "DTS" or "Atmos" instead of "PCM". Each format can be switched off; switched-off and other formats (AAC, FLAC, …) are decoded. Dolby Digital Plus, TrueHD and DTS-HD need HDMI; over an optical or coax S/PDIF cable keep only Dolby Digital and DTS.
* **Decode in MatryoshkaV2 (PCM)** decodes everything.
* **Exclusive mode** (Windows, on by default) sends the sound bit for bit, without the Windows mixer; needed for TrueHD and DTS-HD. While a movie plays, other programs cannot use that device.
* **Audio device:** "System default" or a specific output, e.g. the HDMI output of the graphics card the receiver is connected to. **Speakers** (for decoded sound) and **Audio delay** (−500 to +500 ms).
* **Video:** hardware decoding, high-quality scaling, deband, deinterlace.

During passthrough the player bar shows what goes to the receiver, e.g. "DTS-HD Master Audio 5.1 · 2304 kbps → receiver", instead of the volume slider: the volume is set on the receiver. Changes apply to the next movie without a restart.

## 11. Remote control

MatryoshkaV2 can be used from the sofa without a mouse: with the keyboard, or with any IR remote and a **FLIRC USB receiver**, which turns remote buttons into key presses. In the FLIRC program, teach each remote button the key shown in **About › Remote control** (Shift+F1):

![About › Remote control: the key map](images/24-remote-control.png)

The most important keys:

| Remote button | Key | What it does |
|---|---|---|
| Arrows | ↑ ↓ ← → | Move between posters and episodes; up from the top row reaches the header, right from the last column the A–Z strip |
| OK | Enter | Open the details, play, choose |
| Back | Backspace | Close the details, clear the letter filter; stop in the player |
| Play / Pause | Media keys or Ctrl+P | Play the movie or the next episode at once |
| Stop | Media Stop or Ctrl+Shift+S | Stop the player |
| Red / Green | Ctrl+1 / Ctrl+2 | Library / Media Center |
| Yellow | Tab | Next area (posters → header → A–Z strip); in a show: episodes ↔ seasons; in the Library: list ↔ Scan all |
| Blue | F3 | Next sort order |
| A spare button | W | Mark the episode watched / unwatched |
| Home | Ctrl+Shift+F9 | Start MatryoshkaV2 in the Media Center, or bring it to the front |
| A spare button | Alt+F4 | Close MatryoshkaV2 or the player |

* **Key test:** in About › Remote control, press OK or click the box at the top, then press remote buttons: it shows which key arrives. Esc ends the test.
* **Starting from the remote:** the installer's Start menu entry "MatryoshkaV2 Media Center" has the shortcut key Ctrl+Shift+F9 (active after a restart). With the portable ZIP, create a shortcut to `MatryoshkaV2.exe --mediacenter` and give it a shortcut key. On Linux, assign a keyboard shortcut to `matryoshkav2 --mediacenter`.
* The mouse pointer hides after 3 seconds without movement, or when a key is pressed, so nothing stays highlighted; moving the mouse brings it back.
* FLIRC can also wake the computer from sleep with the power button (see the FLIRC documentation).

**When the display turns off:** when Windows switches the display off while no movie plays, MatryoshkaV2 minimizes itself and comes back as it was when the display turns on again.

## 12. Backup and restore

**Settings › Backup & Restore** saves everything into one ZIP file, to move to another computer or to keep a copy.

![Settings › Backup & Restore](images/22-settings-backup.png)

* **Back up…** shows four parts with their size: Settings (including the TMDB key), Scan folders and drives, Library, Covers and TMDB data. Switch off what you don't need (covers can be downloaded again), then choose where to save the ZIP.
* **Restore…** opens a backup and shows when and with which version it was made. Choose the parts, then **Restore and restart**: the chosen parts *replace* the current ones and MatryoshkaV2 restarts.
* A backup works on Windows and Linux alike. After restoring on a computer where the drives are reached differently, use **Re-map…** on the offline folders (see [chapter 3](#3-scan-folders)).

## 13. Settings reference

Open the settings with the gear in the top bar or **Ctrl+,**.

**General**

![Settings › General](images/17-settings-general.png)

* Start in full screen; keep the taskbar visible in full screen.
* Start in Library or Media Center mode.
* Font size (80–160 %) for all text.
* Data folder, with **Open folder**; **Reset all settings…** (scan folders, library, covers and the TMDB key stay).

**Scan & MediaInfo**

![Settings › Scan & MediaInfo](images/18-settings-scan.png)

* Automatic scan; parallel reads for local drives and network shares; how often drives are checked (2–30 s).
* File types; MediaInfo analysis speed and track titles; MediaInfo library status.

**Player** – the player, what happens when a movie starts, volume, languages and extra arguments (see [chapter 9](#9-playing-movies)).

![Settings › Player](images/19-settings-player.png)

**Audio & Video** – see [chapter 10](#10-sound-and-picture).

**TMDB** – key, languages, poster size, backdrops, director and cast, automatic matching, and the buttons **Match new movies now**, **Match all again** and **Refresh data and posters**.

![Settings › TMDB](images/21-settings-tmdb.png)

**Backup & Restore** – see [chapter 12](#12-backup-and-restore).

## 14. Data folder, logs and troubleshooting

Everything MatryoshkaV2 stores is in one folder:

* Windows: `%LOCALAPPDATA%\MatryoshkaV2`
* Linux: `~/.local/share/MatryoshkaV2`

It holds `config.json` (settings), `volumes.json` (drives and scan folders), `library.json` (the library), `covers\` and `tmdb\`. Library entries store a drive ID plus a path on that drive, never a drive letter, so the library survives changed letters and works across computers.

**Logs** are in the `logs` sub-folder:

* `matryoshka.log` – start, display on/off, screens, player start and stop, warnings. The previous start's log is kept as `matryoshka.log.old`.
* `mpv-embedded.log` – the integrated player.

**Common questions**

* *A drive shows as offline although it is connected.* Click the refresh button in the Scan folders header. For a network share, check that the machine is awake (Wake button) and reachable.
* *A movie has the wrong title or no poster.* Rename the folder to "Title (Year)" and rescan, or use **Fix match…**.
* *A show is split into two, or a movie shows up as an episode.* Check the folder structure (`Show (Year)\Season 01\…`), or correct it with Fix match and its Movie | Series switch.
* *The receiver shows PCM instead of DTS or Atmos.* Settings › Audio & Video: choose Passthrough, the right audio device (the HDMI output the receiver is connected to) and Exclusive mode. Over optical or coax, only Dolby Digital and DTS can pass through.
* *Windows blocks the program.* See the SmartScreen note in [chapter 1](#1-installing).

## 15. License and credits

MatryoshkaV2 is free software under the **GNU General Public License v3.0**. The source code is on GitHub (crucifythemadness/MatryoshkaV2).

It is built with Qt 6 (LGPL v3) and uses MediaInfo (BSD-2-Clause), libmpv with FFmpeg (GPL v2 or later), miniz (MIT) and the Inter, Manrope and JetBrains Mono fonts (SIL Open Font License). The license texts are in the `LICENSES` folder of the package.

This product uses the TMDB API but is not endorsed or certified by TMDB.

![About MatryoshkaV2](images/23-about.png)
