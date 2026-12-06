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

## 0.6.10 – Clicks no longer go through the About dialog
* Clicking the TMDB logo or a link in the **About** dialog no longer also selects the movie behind the dialog.

## 0.6.11 – Media Center with the keyboard or a remote control
* The Media Center can now be used without a mouse: with the keyboard, or with any IR remote and a **FLIRC USB receiver** (FLIRC turns remote buttons into key presses).
* **Poster wall:** the arrow keys move a frame from poster to poster (the first key press only shows the frame), **Page Up/Down** scroll a screen, **Home/End** jump to the first/last poster. **Enter** opens the details, **Play/Pause** (media key) plays the movie, or the next episode of a show, at once. **Tab** switches between Movies and Series, **F3** changes the sort order. A letter or digit key works like the A–Z strip; **Backspace** or **Esc** shows everything again. The frame disappears when you move the mouse.
* **Movie details:** **Enter** or **Play** plays (the Play button has a light ring), **Backspace** or **Esc** closes.
* **Show details:** **Up/Down** move between the Continue button and the episodes, **Left/Right** or **Page Up/Down** change the season, **Enter** or **Play** plays, **W** marks the episode watched/unwatched, **Backspace** or **Esc** closes.
* **About › Remote control** (or **Shift+F1**) shows which key to teach each remote button in the FLIRC program, and what it does in MatryoshkaV2 and in the player. Suggested map: arrows, OK = Enter, Back = Backspace, Exit = Esc, Play, Pause (or one Play/Pause button), Stop, FF/Rewind = Media Next/Previous, volume keys, Channel +/− = Page Up/Down, Red = Ctrl+1, Green = Ctrl+2, Yellow = Tab, Blue = F3, Menu = F11, Info = F1, a spare button = W, Home/TV = Ctrl+Shift+F9.

## 0.6.12 – Start MatryoshkaV2 from the remote control
* Only one MatryoshkaV2 runs at a time. Starting it again (Start menu, desktop icon, remote) brings the open window to the front instead of opening a second one.
* The installer adds a Start menu entry **MatryoshkaV2 Media Center** with the shortcut key **Ctrl+Shift+F9** (option "Start menu entry … for a remote control", on by default). Windows starts it from any program: teach a remote button (e.g. Home) **Ctrl+Shift+F9** in the FLIRC program. MatryoshkaV2 then opens in the Media Center in full screen, or, if it is already running, comes to the front in the Media Center.
* Portable ZIP: create a shortcut to `MatryoshkaV2.exe` yourself, add ` --mediacenter` to the target, put it on the desktop or in the Start menu, and set a shortcut key in its properties.
* Linux: assign a keyboard shortcut to `matryoshkav2 --mediacenter` in the desktop's settings.
* FLIRC can also wake the computer from sleep with the remote's power button (see the FLIRC documentation).

## 0.6.13 – Remote control: header and A–Z strip, Play and Pause, key test, new start key
* **Header and A–Z strip with the remote:** on the poster wall, **Up** in the top row moves a ring into the header (Movies, Series, Wake, quality and sort buttons): **Left/Right** move along it, **OK** chooses, **Down** or **Back** returns to the posters. **Right** in the last column moves to the A–Z strip: **Up/Down** pick a letter, **OK** filters, **Left** or **Back** returns. **Tab** (the Yellow button) goes posters → header → A–Z strip → posters, **Shift+Tab** backwards. Movies/Series is now switched in the header.
* Remotes with **separate Play and Pause buttons** (e.g. RC6 remotes with FLIRC) now work: **Play** plays the poster or episode, **Pause** is for the player. Remotes with one Play/Pause button work as before.
* **Key test:** in **About › Remote control**, press **OK** (Enter) or click the box at the top, then press remote buttons: it shows which key arrived (e.g. "Media Play", "Ctrl+Shift+F9"). Handy while teaching the buttons in the FLIRC program. **Esc** ends the test, or it ends by itself after 10 seconds without a key.
* The Start menu entry **MatryoshkaV2 Media Center** now has the shortcut key **Ctrl+Shift+F9** instead of Ctrl+Alt+M (which did not work on every PC). Teach the remote's Home button Ctrl+Shift+F9 in FLIRC. Installing the update changes the existing entry.
* **Library with the remote:** after switching from the Media Center to the Library (Red button = Ctrl+1), the arrow keys move through the movies at once and the details pane follows. This works in all three views; the **Poster grid** now also reacts to the arrow keys, Page Up/Down, Home/End and Enter (play).
* **Closing with the remote:** teach a spare button **Alt+F4** in FLIRC (the Power button can stay for sleep and wake). Windows closes the window in front with it: MatryoshkaV2, or the player while a movie runs. On the bare desktop, Alt+F4 opens the "Shut down Windows" dialog instead. The key map in About › Remote control lists it.
* **Installer:** under "Additional shortcuts" you can now choose the desktop shortcut **MatryoshkaV2** (starts in the mode from the settings), **MatryoshkaV2 Media Center** (Media Center in full screen), both or none.
* The top bar shows the gear (Settings) before ⓘ (About), and the gear has a new look.

## 0.6.14 – Shorter remote key map, Ctrl+P

* About › Remote control lists fewer buttons: Exit, Info, Menu, Fast forward / Rewind, Volume and Channel are gone. Esc, F1, F11 and Page Up/Down still work and are mentioned in the note below the table.
* Play and Pause can also be taught **Ctrl+P**; in the Media Center Ctrl+P plays the selected movie or the next episode (also from the Pause button). Stop can also be taught **Ctrl+Shift+S**. The player reacts to these keys only if they are assigned there (MPC-HC: Options › Player › Keys).

## 0.6.15 – The mouse pointer hides

* The mouse pointer disappears after 3 seconds without mouse movement, or as soon as a key or remote button is pressed. Nothing stays highlighted under it, so the remote alone is in charge – the mouse can even be switched off.
* Moving the mouse (or clicking, or turning the wheel) shows the pointer again, and the mouse works as usual.

## 0.6.16 – Choosing a season with the remote

* In a show's details, **Tab** (Yellow) jumps to the season buttons and back; Up/Down also pass through them, as they sit between Continue and the episodes. Left/Right choose the season (the episodes change at once), OK goes to its first episode. "Mark season watched" is the last button of that row. The white focus ring now looks the same everywhere (posters, buttons, seasons, episodes).

## 0.6.18 – Installer: restart for the remote

* When the Start menu entry with **Ctrl+Shift+F9** is installed, the last page of the installer asks whether to restart the computer now: Windows picks up the shortcut key for the remote only after a restart. "No, I will restart later" is preselected. With this question on the page, the "Launch MatryoshkaV2" checkbox is not shown.

## 0.6.19 – Full screen with or without the taskbar

* **Settings › General › Keep the taskbar visible in full screen** (on by default): full screen leaves the taskbar free, as before. Switched off, full screen covers the whole display, taskbar included, while MatryoshkaV2 is the active window; Alt+Tab or the Windows key bring the taskbar back. The change applies at once, also while in full screen.

## 0.7.0 – mpv inside MatryoshkaV2, continue where you stopped

* **Settings › Player › mpv integrated (plays inside MatryoshkaV2):** a third player choice. The movie plays in the MatryoshkaV2 window itself, no separate player program is needed (mpv is included). After choosing it, click **Restart now** (MatryoshkaV2 has to restart once to switch its graphics). Switching back to MPC-HC or the external mpv asks for a restart too.
* While a movie plays, the controls appear at the bottom (seek bar, back/forward 10 s, Play/Pause, Stop, audio track, subtitles, volume) and fade out after 3 seconds; moving the mouse or pressing a key shows them again.
* **Keys and remote in the player:** OK / Space / Play-Pause / Ctrl+P = pause and resume, Media Play / Media Pause = play / pause, **Left/Right** = 10 s back / forward, **Up/Down** = 1 minute forward / back, **Tab** (Yellow) = next audio track, **F3** (Blue) = next subtitles (also "off"), **M** = mute, **Back / Esc / Stop / Ctrl+Shift+S** = stop. Mouse: a click pauses, a right click stops.
* With **Full screen** on (Settings › Player › When a movie starts), the movie covers the whole display including the taskbar; afterwards MatryoshkaV2 returns to how it was. With **Close the player when the movie ends** off, the last picture stays until you press Stop.
* Audio and subtitle languages, volume, mute and extra mpv options (e.g. `--hwdec=d3d11va --deband`) in Settings › Player apply to the integrated player too. Entries that are not mpv options are listed in red below the field.
* **Continue watching:** when a movie played with mpv (integrated or external) is stopped partway, MatryoshkaV2 remembers the position. The next **Play** asks **"Resume at 1:12:05"** or **"Start over"** (Left/Right choose, OK confirms, Back cancels). Nothing is remembered in the first minute or in the last 2 minutes (closing credits). Posters, cards and episode rows show a thin bar for how far you got. Mark watched / unwatched clears the position. MPC-HC can remember positions by itself (in its own options), so it gets no question.

## 0.7.1 – Sound untouched to the receiver

* **Settings › Audio & Video** (new page, for the integrated and the external mpv): how sound and picture are output. With MPC-HC selected the page only points to MPC-HC's own setting (LAV Audio › Bitstreaming).
* **Passthrough to the receiver (untouched)**, on by default: Dolby Digital, Dolby Digital Plus, DTS, DTS-HD MA / DTS:X and Dolby TrueHD / Atmos go to the receiver as they are, and the receiver shows e.g. "DTS" instead of "PCM". Each format can be switched off; switched-off and other formats (AAC, FLAC, …) are decoded. Dolby Digital Plus, TrueHD and DTS-HD need HDMI; over an optical or coax S/PDIF cable keep only Dolby Digital and DTS. **Decode in MatryoshkaV2 (PCM)** is the other choice.
* **Exclusive mode** (Windows, on by default): sound goes out bit for bit, without the Windows mixer and its 48 kHz resampling; needed for TrueHD and DTS-HD. While a movie plays, other programs cannot play sound on that device.
* **Audio device**: "System default" or a specific output, e.g. the graphics card's HDMI output the receiver is connected to. **Speakers** (As the device reports, 7.1, 5.1, Stereo) apply to decoded sound. **Audio delay** −500 to +500 ms.
* **Video**: hardware decoding (Auto, Auto copy back, Off), standard or high-quality scaling, deband, deinterlace.
* During passthrough the player bar shows e.g. **"DTS-HD → receiver"** instead of the volume slider: the volume is set on the receiver.
* Changes apply to the next movie, also with the integrated player, without restarting MatryoshkaV2. Extra arguments in Settings › Player still override these settings.

## 0.7.2 – More file formats

* The scanner now finds **MKV, MP4/M4V, M2TS/MTS, TS and WebM** files, not only MKV. Press "Scan all" once to add such files to an existing library.
* **Settings › Scan & MediaInfo › File types**: one chip per format (MKV, MP4, Blu-ray (M2TS), TS recordings, WebM, AVI, MOV); AVI and MOV are off by default. **More extensions** takes anything else (e.g. `mpg, wmv`), without guarantee.
* **Blu-ray and DVD folders** (`BDMV`, `VIDEO_TS`) are skipped: they hold menus, extras and playlists as numbered files, not single movies. Remux the main movie into one file (e.g. M2TS or MKV) to have it in the library. ISO images are not supported.
* TS recordings often have no language tags and no chapters, so their audio column may stay empty.
* The passthrough label in the integrated player is shown in full, e.g. "Dolby Digital Plus → receiver".

## 0.7.3 – What goes to the receiver

* During passthrough the player bar shows the full format, the channels and the bitrate of the audio track that is playing, e.g. **"DTS-HD Master Audio 5.1 · 2304 kbps → receiver"** or **"Dolby Digital Plus with Dolby Atmos 5.1 · 768 kbps → receiver"**. It changes with the audio track (Tab). If only "DTS" is switched on in Settings › Audio & Video, a DTS-HD track shows **"DTS core"**: the receiver gets the core, not the HD part.
* Audio bitrates are shown in **kbps** everywhere (e.g. "640 kbps"); video bitrates stay in Mb/s.

## 0.7.4 – Display stays on during a movie

* While the integrated player plays, Windows (and Linux desktops) no longer switch the display off or start the screensaver. While paused, the usual power settings apply again. (Before, the display went dark after 15 minutes and the player could hang.)
* Troubleshooting: the integrated player writes its log to `logs\mpv-embedded.log` in the data folder (`%LOCALAPPDATA%\MatryoshkaV2` on Windows, `~/.local/share/MatryoshkaV2` on Linux). It is replaced at each start of MatryoshkaV2.

## 0.7.5 – Display off while MatryoshkaV2 is idle

* When Windows switches the display off while no movie plays (Library, Media Center, or a paused movie), MatryoshkaV2 minimizes itself and comes back, as it was, when the display turns on again. If another program (e.g. a paused MPC-HC) is in front, MatryoshkaV2 stays where it is.
* The integrated player frees mpv after every movie; the next movie starts a fresh one. A volume set with the keys or the slider is kept for the next movie.
* Troubleshooting: MatryoshkaV2 writes `logs\matryoshka.log` next to `logs\mpv-embedded.log` (start, display on/off, screens, player start/stop, warnings). The log of the previous start is kept as `matryoshka.log.old`.

## 0.7.6 – "Scan all" with the remote

* In the Library (remote: Red), Tab (remote: Yellow) moves from the movie list to the **Scan all** button, which then shows a white ring. OK starts the scan and the keys go back to the list; Tab, Down or Back return without scanning.
* Up/Down (and the arrows in the poster grid) keep browsing the list, and the details pane shows the selected movie. This works in all three views (table, poster grid, card list).
* While a scan is running, Tab stays on the list.
