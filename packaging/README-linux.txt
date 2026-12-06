MatryoshkaV2 @VERSION@ for Linux (x86_64)
==========================================

MatryoshkaV2 scans your folders for movies and TV series, keeps a searchable library
(also of drives that are offline) and works as a media center on the sofa.

The user guide is MatryoshkaV2-User-Guide.pdf in this folder.

REQUIREMENTS
  64-bit Linux with glibc 2.39 or newer and a graphical desktop (X11 or
  Wayland), e.g. Ubuntu 24.04+, Linux Mint 22+, Debian 13+, Fedora 40+.
  Qt and MediaInfo are bundled - no extra packages are needed to run it.

  To play movies, install mpv:  sudo apt install mpv  (or your distribution's
  package). MatryoshkaV2 finds it automatically; see Settings > Player.
  Or choose Settings > Player > "mpv integrated" to play inside MatryoshkaV2
  (libmpv is bundled).

START
  tar xzf matryoshkav2-@VERSION@-linux-x86_64.tar.gz
  cd matryoshkav2-@VERSION@-linux-x86_64
  ./matryoshkav2

  Optional: ./install-desktop-entry.sh adds MatryoshkaV2 to your application
  menu (for the current user, pointing to this folder). Keep the folder
  where it is afterwards, or run the script again after moving it.

WHERE IS MY DATA?
  ~/.local/share/MatryoshkaV2/
    config.json    settings, window and panel sizes
    volumes.json   scan folders and drive names
    library.json   the movie library
    covers/ tmdb/  posters and TMDB data

  Settings > Backup & Restore saves all of it into one ZIP file, e.g. to move
  from Windows to Linux. Settings > General shows the folder.

TROUBLESHOOTING
  "could not load the Qt platform plugin xcb": install your distribution's
  basic X11/OpenGL libraries (e.g. Ubuntu: sudo apt install libgl1 libegl1
  libfontconfig1 libx11-xcb1).

  MatryoshkaV2 runs on X11 (XWayland on Wayland desktops) so it can restore
  its window position. To try native Wayland: QT_QPA_PLATFORM=wayland ./matryoshkav2

LICENSES
  MatryoshkaV2 is free software under the GNU General Public License v3.0,
  see LICENSE.txt. It uses Qt (LGPL v3), MediaInfoLib (BSD-2), libmpv with
  FFmpeg (GPL v2+), miniz (MIT) and the Inter, Manrope and JetBrains Mono
  fonts (OFL), see LICENSES/.
  This product uses the TMDB API but is not endorsed or certified by TMDB.
