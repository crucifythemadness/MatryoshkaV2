# MatryoshkaV2 – Roadmap

## Milestones to 1.0.0
| | Milestone | Content | Status |
|---|---|---|---|
| M1 | Foundation | CMake/presets, QML module, Theme + font scale, AppConfig (two layout sets), full-screen/windowed window logic, volume IDs, scan folders panel (online dots, free space, drive names), app icon, SAD | **done** |
| M2 | Scan & Library | MediaInfo reader, badges (720p/1080p/4K, H.264/HEVC, HDR), parallel scanner with progress + cancel, auto-scan option (manual default), library JSON store, moved/duplicate detection, library table + search + filters + details pane, statistics, view-mode setting | **done** |
| M3 | Playback & Media Center | MPC-HC (Windows) / mpv (Linux) launcher with configurable switches, Settings › Player, play count / last played, minimize while playing, Media Center mode (poster wall, chips, sorting, A–Z, detail overlay) | **done** |
| M4 | TMDB | API client (user's key), matching by "Title (Year)", covers cache, 6-month refresh, Settings › TMDB, Fix Match dialog, **poster grid** view mode in Library mode | **done** |
| M5 | Finish | Backup/restore (incl. covers), About dialog, settings polish, Linux Docker build + packaging, Windows deployment (ZIP + installer) | **done** |
| M6 | TV series | A: episode detection, library format 2 + migration, Movies / Series in Library mode, watched marks · B: Media Center show wall + show overlay (seasons, episodes, Continue) · C: TMDB TV (show posters, episode titles, Fix match for shows) | **done** |
| – | 0.6.1 | **Re-map scan folders** (requested 2026-10-22 after a restore on a second machine, where local disks were network shares): a folder points to a new location, its entries keep their history | **done** |
| – | 0.6.2 | **Wake-on-LAN** (requested 2026-10-25): wake the hibernated machine behind a network share from its folder row or the Media Center, with a dialog (machine, IP, MAC, busy indicator, 60 s, Cancel) | **done** |
| – | 0.6.3 | **Faster offline detection** (requested 2026-10-25): configurable drive check interval (2–30 s), quick TCP check of network machines, re-check on network changes | **done** |
| – | 0.6.4 | **About Qt** (requested 2026-10-25): Qt's About Qt information as a page of the About dialog | **done** |
| – | 0.6.5 | **Wake button at start-up** (reported 2026-10-25): the Media Center Wake chip is missing when the shares are already offline at start-up | **done** |
| – | 0.6.6 | **Media Center header** (reported 2026-10-25, 1920×1080 TV): "Last played" and the A–Z strip cut off; header now one or two rows, scrolls as a last resort | **done** |
| – | 0.6.7 | **Card list view** (agreed 2026-10-18, done 2026-10-27): third Library view mode, one wide card per movie with title + year, badges, all audio/subtitle languages | **done** |
| – | 0.6.8 | **Renamed folder/file** (reported 2026-10-27): a folder renamed to fix the year kept the old year after a rescan; now the old automatic TMDB match is dropped and the movie is matched again | **done** |
| – | 0.6.9 | **Back after playback** (reported 2026-10-27): MatryoshkaV2 stayed minimized after MPC-HC was quit early; now it always comes back when the player is closed | **done** |
| – | 0.6.10 | **About dialog click-through** (reported 2026-11-07): a click on the TMDB logo selected the movie behind the dialog | **done** |
| – | 0.6.11 | **Keyboard / remote control** (requested 2026-11-07): Media Center fully usable with keys (FLIRC IR receiver), key map in About › Remote control | **done** |
| – | 0.6.12 | **Start from the remote** (requested 2026-11-07): single instance, `--mediacenter`, installer hotkey Ctrl+Alt+M | **done** |
| – | 0.6.13 | **Remote test feedback** (reported 2026-11-08): Library keys after switching from the Media Center, Media Center desktop shortcut option, TV-style areas (header, A–Z strip), separate Play / Pause buttons, key test in About › Remote control, start hotkey Ctrl+Shift+F9, gear redrawn, Settings before About | **done** |
| – | 0.6.14 | **Key map trimmed** (requested 2026-11-08): Exit, Info, Menu, FF/REW, Volume, Channel rows removed; Ctrl+P for Play/Pause, Ctrl+Shift+% for Stop | **done** |
| – | 0.6.15 | **Pointer hides** (requested 2026-11-08): after 3 s without mouse movement or on a key press; hover highlights cleared, the mouse takes over again when moved | **done** |
| – | 0.6.16 | **Season choice with the remote** (reported 2026-11-08): Tab and Up/Down reach the season chips of a show | **done** |
| – | 0.6.17 | **Stop key** (requested 2026-11-08): Ctrl+Shift+S instead of Ctrl+Shift+% (assignable in MPC-HC) | **done** |
| – | 0.6.18 | **Installer restart offer** (requested 2026-11-08): restart choice on the last page when the remote hotkey entry is installed | **done** |
| – | 0.6.19 | **Taskbar in full screen** (requested 2026-11-18): setting "Keep the taskbar visible in full screen" (default on); off = full screen covers the taskbar while MatryoshkaV2 is active | **done** |
| – | 0.7.0 | **mpv integrated + resume** (requested 2026-11-18): third player choice that plays inside MatryoshkaV2 (libmpv, own controls, remote keys); "Resume / Start over" for movies stopped partway, also with the external mpv; progress bars | **done** |
| – | 0.7.1 | **Audio & Video settings** (requested 2026-11-30): new Settings page for both mpv players; audio passthrough to the receiver (DTS, TrueHD, …) as the default, exclusive mode, device, speakers, delay, hardware decoding, scaling, deband, deinterlace; changed settings reach the next movie without a restart | **done** |
| – | 0.7.2 | **More file formats** (requested 2026-11-30): MKV, MP4/M4V, M2TS/MTS, TS, WebM by default, AVI/MOV optional, chips in Settings › Scan; Blu-ray/DVD folders skipped; passthrough label no longer cut off | **done** |
| – | 0.7.3 | **Passthrough details** (requested 2026-11-30): player bar shows format name (incl. Atmos / DTS:X), channels and bitrate going to the receiver; audio bitrates in kbps everywhere | **done** |
| – | 0.7.4 | **Player hang after ~15 min** (reported 2026-12-02): the display stays on while the integrated player plays; render thread never waits inside mpv; mpv log in `logs/` | **done** |
| – | 0.7.5 | **Display off while idle** (reported 2026-12-04): mpv is released after every movie; while the display is off MatryoshkaV2 waits minimized and comes back with the display; app log `logs/matryoshka.log` | **done** |
| – | 0.7.6 | **Scan all with the remote** (requested 2026-12-06): in the Library, Tab (Yellow) moves between the list and "Scan all"; OK scans, the arrows keep browsing the details | **done** |
| – | 1.0.0 | **First public release:** user guide with screenshots (Markdown + PDF, in every package), README with the SignPath code signing policy, release workflow on GitHub Actions; episodes in per-episode release folders get the right show name | **ready** (waiting for the release) |

## After 1.0.0 (agreed, not scheduled)
### Other ideas
* Signed Windows builds through SignPath Foundation (apply after the repository is public; then version 1.0.1, see `docs/signing.md`).
* Blu-ray/DVD folders (`BDMV`, `VIDEO_TS`) and ISO images as one entry each, playing the main title (skipped by the scanner since 0.7.2).
* SQLite library store behind the `ILibraryStore` interface if the JSON library grows too large.
