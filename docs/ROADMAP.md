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
| – | 1.0.0 | User guide with screenshots, built from the SAD | planned |

## After 1.0.0 (agreed, not scheduled)
### Card list view (version 2)
Agreed 2026-10-18: Library mode gets a third view mode, a **card list**. It shows one wider row per movie with title and year, badges as chips, and audio/subtitle languages on a second line. The setting (`library.viewMode = "cards"`) and the disabled toolbar button exist since M2; only the view itself is missing.

### Re-map scan folders after a restore
Requested 2026-10-22 after a restore on a second machine. There the backed-up scan folders were local drives, but on the new machine the same data is reached through network shares. The user had to remove the folders and add them again as shares. Ideas for making this easier:
* After a restore, or whenever a scan folder is offline, offer **"Re-map…"**. The user picks the new location (local drive or share), and the folder's volume ID and relative base are rewritten.
* Keep the library entries under that folder (play counts, TMDB matches, covers) instead of rescanning them as new files. Their stored volume ID + relative path is rewritten to the new location.
* Check the remap by comparing a few known files (name + size) at the new location before applying it.

### Other ideas
* More container formats (MP4, AVI, M2TS) – the scanner's extension list is configurable from M2 on.
* SQLite library store behind the `ILibraryStore` interface if the JSON library grows too large.
