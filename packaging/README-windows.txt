MatryoshkaV2 @VERSION@ for Windows 10/11 (64-bit)
=================================================

MatryoshkaV2 scans your folders for movies and TV series, keeps a searchable library
(also of drives that are offline) and works as a media center on the sofa.

The user guide is MatryoshkaV2-User-Guide.pdf in this folder.

START
  Installer: run MatryoshkaV2-@VERSION@-setup.exe and start MatryoshkaV2 from
  the Start menu.

  Portable ZIP: unzip anywhere and double-click MatryoshkaV2.exe. Keep all
  files of this folder together (the DLLs and sub-folders are required).

  To play movies, install MPC-HC (https://github.com/clsid2/mpc-hc/releases),
  which MatryoshkaV2 finds automatically, or choose Settings > Player >
  "mpv integrated" to play inside MatryoshkaV2 (included, nothing to install).
  MediaInfo is included.

WHERE IS MY DATA?
  %LOCALAPPDATA%\MatryoshkaV2\
    config.json    settings, window and panel sizes
    volumes.json   scan folders and drive names
    library.json   the movie library
    covers\ tmdb\  posters and TMDB data

  The same folder is used by the installed and the portable version.
  Uninstalling MatryoshkaV2 does not delete it.
  Settings > Backup & Restore saves all of it into one ZIP file.
  Settings > General shows the folder.

LICENSES
  MatryoshkaV2 is free software under the GNU General Public License v3.0,
  see LICENSE.txt. It uses Qt (LGPL v3), MediaInfoLib (BSD-2), libmpv with
  FFmpeg (GPL v2+), miniz (MIT) and the Inter, Manrope and JetBrains Mono
  fonts (OFL), see LICENSES\.
  This product uses the TMDB API but is not endorsed or certified by TMDB.
