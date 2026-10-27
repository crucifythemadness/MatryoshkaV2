# User guide – pending notes

User-visible changes collected per milestone. The user guide itself
(`docs/MatryoshkaV2-User-Guide.md`, with screenshots) is written once before 1.0.0.

## M1 – Foundation
* **Start-up:** MatryoshkaV2 starts in full screen by default. Full screen leaves the taskbar visible. Displays below 1920×1080 automatically start in a window. **F11** switches between full screen and window.
* **Modes:** the switch in the top bar selects **Library** (Ctrl+1) or **Media Center** (Ctrl+2).
* **Scan folders** (left panel of Library mode):
  * **Add folder…** opens a folder picker. Local disks, USB drives and network shares (UNC paths or mapped drive letters) all work.
  * A folder that is already covered by another scan folder is refused. Adding a parent folder replaces the sub-folders it contains.
  * Each row shows a green (online) or red (offline) dot, the drive name, the path and the free space with a usage bar. Offline drives show the last known values.
  * Hovering a row reveals **Rename drive** (a friendly name such as "Black WD 4TB") and **Remove folder**. Removing a folder never touches the files.
  * Drives are recognised by their ID, not their letter. A USB disk that comes back as F: instead of E: is still the same drive.
  * The status is checked every 10 seconds; the refresh button checks immediately.
* **Settings** (gear icon or Ctrl+,) › General:
  * Start in full screen.
  * Start mode (Library or Media Center).
  * Font size slider (80–160 %).
* Window size and position, and the widths of the resizable panels, are remembered. Window mode and full screen each keep their own set of panel widths.

## M2 – Scan & Library
* **Scanning:**
  * **Scan all** (toolbar or F5) reads every online scan folder. The rescan button on a folder row (on hover) scans just that folder.
  * A bar under the toolbar shows the progress: first "Looking for movies… N files found", then "Reading media info… x of y" with a percentage. **Cancel** stops the scan and leaves the library unchanged.
  * Only new or changed files are read again, so a repeated scan is quick.
  * Offline drives are never scanned. Their movies stay in the library, shown dimmed with a red dot.
* **Automatic scan** (Settings › Scan & MediaInfo): *Manual* (default) or *At startup and whenever a drive comes online*.
* **The library table:**
  * Columns: online dot, title, year, quality (4K/1080p/720p/SD), codec (H.264, HEVC, AV1 …) with an HDR/DV badge, audio languages, subtitle languages, length, size and drive.
  * Click a column header to sort, click again to reverse. Drag the left edge of a header to resize a column. Widths are remembered separately for window and full screen.
  * Keyboard: ↑/↓, PgUp/PgDn, Home/End.
* **Search** (Ctrl+F) takes free text (title, year, file or folder name, drive name) plus keywords, all combined:
  * `4k`, `1080p`, `720p`, `sd`
  * `hevc`, `h264`, `av1`, `hdr`, `dv`
  * `audio:de`, `audio:german`, `sub:en`
  * `online`, `offline`, `dup`, `year:2023`
  * The chips below the search field filter by quality, codec, HDR, online only and duplicates.
  * The selected movie stays selected while it matches. If a search or filter hides it, the first match is selected, so the details always belong to a movie in the list.
* **Details pane** (right): title and year, large badges, and where the file is. For an offline file: "On 'Black WD 4TB' (offline) in /Films/2023". It also shows video details, every audio track (language, format, channels, bitrate, default), all subtitle languages (forced marked), file size, length and bitrate, plus other copies of the same movie.
* **Statistics:** each folder row shows "N movies · size". The card at the bottom of the left panel shows movies total, online, offline and total size.
* **Duplicates and moved files:** files with the same size, bitrate and length are duplicates (marked ⧉, "Duplicates" chip). A file moved to another folder is recognised on the next scan and keeps its entry.
* **Settings › Scan & MediaInfo:**
  * Automatic scan, parallel reads for local drives and network shares (1–4), file extensions (default `mkv`).
  * MediaInfo analysis speed (Fast / Normal / Thorough) and whether to read track titles.
  * MediaInfo library status, with an option to choose another `MediaInfo.dll`.
* **View modes:** only the table exists today. The poster grid follows with TMDB covers, the card list in 0.6.7.
* Removing a scan folder also removes its movies from the library. The files on the drive are never touched.

## M3 – Playback & Media Center
* **Playing a movie:**
  * In Library mode, double-click a row, press Enter, or click **Play** in the details pane.
  * In Media Center mode, click a poster, then the big **Play** button.
  * Movies on offline drives cannot be played; a message names the drive.
* **Player** (Settings › Player):
  * MPC-HC (Windows default, found automatically) or mpv (Linux default). **Browse…** picks another executable, **Auto** goes back to automatic detection.
  * Switches: full screen, start playing immediately, close the player at the end, start muted, always open a new player window, open in the background.
  * Monitor ("Same as MatryoshkaV2" or a fixed monitor), volume, MPC-HC window layout (view preset).
  * For mpv, preferred audio and subtitle languages.
  * Extra arguments, plus a live **command line preview**.
  * *Minimize MatryoshkaV2 as soon as the player window appears* (on by default). MatryoshkaV2 waits until MPC-HC or mpv is really visible, so nothing else flashes up; if no window shows within 10 s it minimizes anyway. The window comes back when the player closes. If MPC-HC was already open and took over the movie, it comes back once that MPC-HC window is closed (0.6.9). MatryoshkaV2 steps aside without taking the focus, so the player stays in front.
* **Media Center mode** (mouse only):
  * Shows only movies on connected drives, as a poster wall. Generated posters (colour and initial) are shown until TMDB covers arrive.
  * Chips filter by quality (All, 4K, 1080p, 720p, HDR). Sort buttons: A–Z, Newest, Year, Last played. The **A–Z strip** on the right shows one letter; letters without movies are dimmed, "All" resets.
  * Click a poster to see details: title, year, length, size, quality badges, audio and subtitle languages, and how often and when it was played.
  * Close the details with ✕, a click outside, or the **right mouse button**.
* MatryoshkaV2 counts how often each movie was played and remembers when. The count survives rescans and moved files.

## M4 – TMDB (posters, plot, cast)
* **Setup** (Settings › TMDB):
  * Switch on "Load posters, plot and cast from TMDB".
  * Paste your free personal TMDB key (themoviedb.org › Settings › API; the "API key" or the "API read access token" both work). **Test key** checks it.
  * Preferred language (e.g. de-DE), fallback language (en-US) and region (CH). Missing German texts come from the fallback language. Posters are chosen in the same order, then without text.
  * Poster size (342 / 500 / 780 px / original), backdrops on/off, director and cast on/off.
  * *Match new movies automatically after each scan* (on by default). Buttons: **Match new movies now**, **Match all again**, **Refresh data and posters**.
  * The page shows the TMDB logo and the notice "This product uses the TMDB API but is not endorsed or certified by TMDB".
* **Matching:** MatryoshkaV2 searches TMDB with the folder's "Title (Year)". Umlauts written as ae/oe/ue and different punctuation still match. The year must fit (±1), so a remake is never picked for the original. A line under the toolbar shows the progress, with **Stop**.
* **What you get:**
  * The TMDB title (in your language) and year in the table, grid and Media Center.
  * In the details pane: poster, tagline, ★ rating, genres, runtime, director, original title, plot and cast, plus a **TMDB ↗** link.
  * In Media Center: real posters, the plot, and the backdrop as a faded background of the detail view.
  * Search also finds genres, directors and actors (e.g. `pacino`, `thriller`).
* **Fix match…** (details pane, Library mode):
  * The search field is pre-filled with title and year; the results show posters and plots, and the current match is marked. **Use this** sets the movie.
  * **Not on TMDB** stops automatic matching for that file.
  * A manual choice is never changed by automatic matching.
* **Poster grid:** the second view button in the Library toolbar shows posters instead of the table. Click selects, double-click plays.
* **Offline and six-month rule:** posters and texts are stored locally, so they also show while a drive is offline. As TMDB's terms require, data is refreshed after five months and hidden after six months until it has been refreshed.

## M5 – Finish (backup, About, settings, packages)
* **About** (ⓘ in the top bar, or F1): version, build date, Qt, compiler, system, license, the TMDB notice, and **About the developers** (Claude, CrucifyTheMadness with links).
* **Settings › Backup & Restore:**
  * **Back up…** shows the four parts with their size: Settings (incl. TMDB key), Scan folders and drives, Library, Covers and TMDB data. All are on; switch off what you do not need (covers can be downloaded again). Then choose where to save the ZIP (default `MatryoshkaV2-Backup-<date>.zip` in Documents). A progress bar with **Cancel** is shown; a cancelled backup leaves no file.
  * **Restore…**: **Choose…** a backup. The dialog shows when and with which version it was made and offers the parts it contains. **Restore and restart** asks once more, then MatryoshkaV2 closes and starts again with the restored parts. The chosen parts *replace* the current ones (covers are replaced, not merged).
  * The same backup works on Windows and Linux.
* **Settings › General:**
  * **Data folder** shows where everything is stored, with **Open folder**.
  * **Reset all settings…** (with confirmation) sets all options back to their defaults. Scan folders, library and covers stay, and so do the window position, panel sizes and the TMDB key.
* **Packages (screenshots of the installer):**
  * Windows: `MatryoshkaV2-<version>-setup.exe` installs for the current user (no admin rights; "for all users" is offered), with a Start menu entry, an optional desktop icon and an uninstaller. Uninstalling keeps your data. `MatryoshkaV2-<version>-win64.zip` is the portable version (unzip, start `MatryoshkaV2.exe`).
  * Linux: `matryoshkav2-<version>-linux-x86_64.tar.gz` – unpack, run `./matryoshkav2`; `./install-desktop-entry.sh` adds a menu entry. Install mpv for playback. Needs glibc 2.39+ (Ubuntu 24.04, Mint 22, Debian 13, Fedora 40 or newer).

## After M5 – fixes from day-to-day testing
* **Media Center details:** the **Play** button is always visible inside the detail view, even on a Full HD screen with a large font size. A long plot is shortened with "…". More than 10 audio or subtitle languages end in a "+N" chip (all of them are listed in Library mode).
* While the detail view is open, clicks no longer reach the posters behind it, so you can't open another movie by accident. The mouse wheel no longer scrolls the poster wall behind it either.

## M6 – TV series
* **Recognising episodes** happens automatically on every scan (and once for your existing library when you first start this version). A file is an episode if:
  * its name contains `S01E02`, `s1e2`, `S01E01E02` (two episodes in one file) or `1x02`, or
  * it lies in a season folder: `Season 01`, `Staffel 1`, `Saison 3` or `Specials`. There a number is enough: `05 - Der Fall.mkv`, `E05`, `Folge 5`.
  * The show name comes from the folder above the season folder (`Dark (2017)/Season 01/…` → *Dark*, 2017), else from the file name before `S01E02`.
  * The episode title is the text after `S01E02` (`Dark - S01E02 - Lies.mkv` → *Lies*).
  * Everything else stays a movie. Episodes that were wrongly matched to a TMDB movie before are reset.
* **Library mode:** the **Movies | Series** switch at the left of the toolbar.
  * *Series* shows all episodes as a table with the columns Show, Ep. (`S01E02`, ✓ = watched) and Episode title. It is sorted by show, then season and episode. Search works as before, e.g. `dark s02e05`.
  * The poster grid is for movies; series get their poster wall in Media Center.
  * The details of an episode show "S01E02 · title" and a **Mark watched / unwatched** button.
* Scan folders show "N movies · M episodes", and the totals card shows movies and episodes separately.
* **Column widths** in the Library table: drag the line between two column headers. The column to its left gets wider, the one to its right narrower, and everything else stays put. The columns always fit the table, so none is cut off at the right edge.
* **Media Center – series:** the **Movies | Series** switch next to "Ready to play" (remembered).
  * *Series* shows one poster per show. The badge counts the unwatched episodes, or shows ✓ when all are watched. Sorting (A–Z, Newest, Year, Last played) and the A–Z strip work as for movies.
  * Click a show to open it:
    * **Continue: S02E05** plays the next unwatched episode (the one after the last watched, so a skipped episode comes up again later). Before the first episode it reads **Play S01E01**.
    * Season tabs, and **Mark season watched / unwatched**.
    * The episode list: click ✓ to mark one episode watched or unwatched, and **▶ Play** to play it. Episodes on drives that are not connected are dimmed. Long seasons scroll with the mouse wheel; a soft fade at the edge shows that there are more episodes.
  * Close the show with ✕, a click outside, or the right mouse button.
* **TMDB for series** (with TMDB switched on, like for movies):
  * Each show is matched once, for all its episodes, by the show name and year from the folder (e.g. `Dark (2017)`).
  * The show gets its poster, backdrop, plot, rating, genres and creators. Episodes get their TMDB titles and plots in your language, or in the fallback language where TMDB has none or only "Episode 3".
  * Newly scanned seasons of a matched show are completed automatically.
  * Library mode shows the TMDB show name and episode titles. The details of an episode show the show poster, rating, genres, "Created by", the episode plot and a **TMDB ↗** link.
  * **Fix match…** for an episode searches TV shows and applies the choice to all episodes of that show. **Not on TMDB** marks the whole show.
  * The **Movie | Series** switch in Fix match also corrects a wrong detection: choosing a show for a "movie" turns the file into an episode, and choosing a movie for an "episode" turns it into a movie. The choice is kept on every rescan.

## 0.6.1 – Re-map a scan folder
* **When:** a scan folder moved, or is reached differently on this computer. Typical case: on one PC the movies are on a local disk (`D:\Filme`), on the Media Center PC the same disk is a network share (`\nas\filme`), e.g. after restoring a backup there. The folder then shows as offline.
* **How:** hover the folder row and click **Re-map…** (link icon). Choose the folder's new location. This works while the folder is offline, but not while a scan is running.
* MatryoshkaV2 first looks for a few of the folder's files at the new location. If none of them is there, it asks before going on, so a wrong folder is noticed.
* The movies and episodes keep everything: play counts, watched marks, TMDB matches, posters. Nothing is scanned again.
* If the new location was already added as a scan folder (and scanned), both are merged: the duplicates disappear and the history is kept.
* A drive name you gave the old drive (e.g. "Black WD 4TB") moves to the new one if that drive was not in the list before.

## 0.6.2 – Wake a network drive (Wake-on-LAN)
* **When:** the computer that provides your network shares sleeps or is hibernated. Its scan folders show as offline, and its movies and series are missing in the Media Center.
* **Where:**
  * *Library mode:* hover the offline folder row and click the **power button**.
  * *Media Center:* a **Wake <machine>** button appears next to Movies | Series while one of your network machines sleeps.
* **The dialog** shows the machine, the share, its IP address and MAC address, and a busy indicator with the seconds counting up. It closes by itself as soon as the share answers again, and a message says "<machine> is awake." It waits at most 60 seconds; **Cancel** stops it at any time.
* **MAC address:** MatryoshkaV2 learns it automatically while the share is online, so it is usually already filled in. If not (first time, or the machine is behind a router), type it in once, e.g. from your router or `ipconfig /all` on that machine. It is kept for all shares of that machine.
* **If nothing happens within 60 seconds,** the dialog says what to check: Wake-on-LAN must be enabled on the machine (BIOS/UEFI and network adapter, also from hibernation), it must be in the same network, and the MAC address must be right. **Try again** sends a new wake-up.

## 0.6.3 – Faster online/offline detection
* **Settings › Scan & MediaInfo › Drives › Check drives every …:** how often MatryoshkaV2 checks whether drives and network shares are online, from 2 to 30 seconds (default 5; before, a fixed 10 seconds).
* A network share whose machine is switched off, sleeps or drops off the network is now shown offline within about 2 seconds of the next check. Before, Windows could take up to a minute to give up on it.
* When this computer's own network connection goes away or comes back (cable, Wi-Fi), the drives are checked at once.

## 0.6.4 – About Qt
* **About** (ⓘ or F1) › **About Qt**: the Qt logo, the Qt version MatryoshkaV2 runs with, and Qt's licensing and trademark information, with links to qt.io/licensing and qt.io. **Back** returns to the About page.

## 0.6.5 – Wake button when MatryoshkaV2 starts
* The **Wake <machine>** button in the Media Center now also appears when the machine was already asleep when MatryoshkaV2 started, within about 2 seconds.
* This works once MatryoshkaV2 (0.6.5 or later) has seen that machine online at least once. Until then the button appears after the first check of the share, which can take up to a minute while Windows waits for the sleeping machine.

## 0.6.6 – Media Center header on smaller screens and with a large font
* When the buttons at the top of the Media Center don't fit in one row (Windows display scaling, a large font size, or several **Wake** buttons), they move to two rows: the title, **Movies | Series** and the Wake buttons on top; the quality filters on the left and the sort buttons on the right below. "Last played" and the A–Z strip are no longer cut off.
* If even that is too narrow, a group of buttons scrolls sideways: turn the mouse wheel over it or drag it. A thin bar below it shows that there is more.
* Several Wake buttons are sorted by machine name.

## 0.6.7 – Card list
* **Library mode › Card list** (third view button next to Table and Poster grid): one wide card per movie with a small poster, the title and year, and the quality badges (resolution, codec, HDR/DV). A ✓ after the year marks movies you have watched. The second line has aligned columns, the same on every card: **Audio** (up to four languages, then "+2" etc.), **Subtitles** (as many as fit; at least two, then "+N"), **length**, **size** and **drive**. Wider windows show more subtitle languages; with a very large font or wide side panels, long drive names are shortened with "…".
* Click a card to show its details, double-click (or Enter) to play. The arrow keys, Page Up/Down, Home and End move the selection like in the table. Offline movies are dimmed.
* The card list is for movies; **Series** are always shown as a table. The choice is remembered.

## 0.6.8 – Fixing a title or year by renaming
* If a movie shows the wrong title or year, rename its folder and/or file (e.g. `Arrival (2015)` → `Arrival (2016)`) and rescan that scan folder (or **Scan all**, F5). MatryoshkaV2 recognises it as the same movie, takes the new title and year, and looks it up on TMDB again, so poster and details follow. Play count, last played and the date added are kept.
* The same works for series: rename the show folder and rescan.
* A match you chose yourself with **Fix match** is kept after a rename. To change it, use Fix match again.

## 0.6.9 – Back after playback
* MatryoshkaV2 now always comes back to the front when you close the player, also when you quit MPC-HC right after starting a movie (before, it stayed minimized in the taskbar).
* If MPC-HC was already open and took over the movie, MatryoshkaV2 stays minimized while that MPC-HC window is open and comes back once you close it.
