#pragma once

#include <QJsonObject>
#include <QString>
#include <QStringList>

// Video player configuration. MPC-HC (Windows) and mpv are external players
// started with a command line; "mpv integrated" (0.7.0) plays inside
// MatryoshkaV2 through libmpv. Configured in Settings > Player and stored in
// the "player" section of config.json.
struct PlayerSettings
{
    enum class Kind { MpcHc, Mpv, MpvEmbedded };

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

    // Settings > Audio & Video (both mpv players, 0.7.1). Passthrough sends the
    // listed formats untouched to the receiver, like MPC-HC with LAV bitstreaming.
    QString audioOutput = QStringLiteral("passthrough");               // "passthrough" | "decode"
    QString audioPassthrough = QStringLiteral("ac3,eac3,dts,dts-hd,truehd"); // mpv --audio-spdif codecs
    bool audioExclusive = true;    // WASAPI exclusive: no Windows mixer, needed for TrueHD / DTS-HD
    QString audioDevice = QStringLiteral("auto");                      // mpv --audio-device
    QString audioChannels = QStringLiteral("auto");                    // "auto" | "7.1" | "5.1" | "stereo"
    int audioDelayMs = 0;
    QString hwdec = QStringLiteral("auto-safe");                       // "auto-safe" | "auto-copy" | "no"
    QString videoQuality = QStringLiteral("standard");                 // "standard" | "high"
    bool deband = false;
    bool deinterlace = false;

    static Kind defaultKind();
    static PlayerSettings fromJson(const QJsonObject &json);
    QJsonObject toJson() const;
};

namespace PlayerProfile {

QString kindName(PlayerSettings::Kind kind);       // "mpc-hc" | "mpv" | "mpv-embedded"
PlayerSettings::Kind kindFromName(const QString &name);
QString displayName(PlayerSettings::Kind kind);    // "MPC-HC" | "mpv" | "mpv (integrated)"

// Command line arguments (without the executable). `monitorIndex` is the
// 1-based monitor to use when settings.monitor == 0 (0 = don't pass one).
// `ipcServer` (mpv only, optional) adds --input-ipc-server so MatryoshkaV2 can
// learn when the video window is up and where playback stopped (MpvIpcWatcher).
// `startMs` > 0 (mpv only) resumes there (--start).
QStringList arguments(const PlayerSettings &settings, const QString &filePath, int monitorIndex,
                      const QString &ipcServer = QString(), qint64 startMs = 0);

// mpv options from Settings > Audio & Video, shared by both mpv players
// (libmpv options for the integrated one, --key=value for the external one).
// Without `explicitDefaults`, settings left at "off" add nothing, so the
// external mpv keeps its mpv.conf. With it, every setting gets a value: the
// integrated mpv runs for the whole session and must be able to switch back.
QList<QPair<QString, QString>> avOptions(const PlayerSettings &settings, bool explicitDefaults = false);

// libmpv options for the integrated player: fixed defaults, the settings, then
// the extra arguments written as "--key=value", "--flag" or "--no-flag".
// Other entries cannot be options and are reported in `ignored`.
QList<QPair<QString, QString>> embeddedOptions(const PlayerSettings &settings,
                                               QStringList *ignored = nullptr);

// true if the user's extra arguments already set an mpv IPC server.
bool hasOwnIpcServer(const PlayerSettings &settings);

// Finds the player: configured path if it exists, else the usual install
// locations / PATH. Empty if not found.
QString findExecutable(const PlayerSettings &settings);

} // namespace PlayerProfile
