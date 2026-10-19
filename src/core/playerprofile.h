#pragma once

#include <QJsonObject>
#include <QString>
#include <QStringList>

// External video player configuration and its command line. Windows uses
// MPC-HC, Linux uses mpv (MPC-HC is Windows-only); both are configured in
// Settings > Player and stored in the "player" section of config.json.
struct PlayerSettings
{
    enum class Kind { MpcHc, Mpv };

    Kind kind = defaultKind();
    QString executable;            // empty = auto-detect
    bool fullscreen = true;        // MPC-HC /fullscreen        mpv --fs
    bool play = true;              // MPC-HC /play (start at once; mpv always plays)
    bool closeAfterPlayback = true;// MPC-HC /close             mpv: exits by default
    bool newInstance = false;      // MPC-HC /new
    int monitor = 0;               // 0 = same monitor as MatryoshkaV2, else 1..n
    int volume = -1;               // -1 = player's own setting, else 0..100
    bool mute = false;             // MPC-HC /mute              mpv --mute=yes
    int viewPreset = 0;            // MPC-HC /viewpreset 1..3, 0 = off
    bool noFocus = false;          // MPC-HC /nofocus
    QString audioLanguage;         // mpv --alang (e.g. "de,en"); MPC-HC uses its own settings
    QString subtitleLanguage;      // mpv --slang
    QString extraArguments;        // appended verbatim (split like a shell)
    bool minimizeWhilePlaying = true;

    static Kind defaultKind();
    static PlayerSettings fromJson(const QJsonObject &json);
    QJsonObject toJson() const;
};

namespace PlayerProfile {

QString kindName(PlayerSettings::Kind kind);       // "mpc-hc" | "mpv"
PlayerSettings::Kind kindFromName(const QString &name);
QString displayName(PlayerSettings::Kind kind);    // "MPC-HC" | "mpv"

// Command line arguments (without the executable). `monitorIndex` is the
// 1-based monitor to use when settings.monitor == 0 (0 = don't pass one).
// `ipcServer` (mpv only, optional) adds --input-ipc-server so MatryoshkaV2 can
// learn when the video window is up (MpvIpcWatcher).
QStringList arguments(const PlayerSettings &settings, const QString &filePath, int monitorIndex,
                      const QString &ipcServer = QString());

// true if the user's extra arguments already set an mpv IPC server.
bool hasOwnIpcServer(const PlayerSettings &settings);

// Finds the player: configured path if it exists, else the usual install
// locations / PATH. Empty if not found.
QString findExecutable(const PlayerSettings &settings);

} // namespace PlayerProfile
