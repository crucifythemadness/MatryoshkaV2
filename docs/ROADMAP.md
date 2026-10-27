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
| – | 1.0.0 | User guide with screenshots, built from the SAD | planned |

## After 1.0.0 (agreed, not scheduled)
### Other ideas
* More container formats (MP4, AVI, M2TS) – the scanner's extension list is configurable from M2 on.
* SQLite library store behind the `ILibraryStore` interface if the JSON library grows too large.
