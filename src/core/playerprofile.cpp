#include "playerprofile.h"

#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>

// ── PlayerSettings ───────────────────────────────────────────────────────

PlayerSettings::Kind PlayerSettings::defaultKind()
{
#ifdef Q_OS_WIN
    return Kind::MpcHc;
#else
    return Kind::Mpv;
#endif
}

PlayerSettings PlayerSettings::fromJson(const QJsonObject &o)
{
    PlayerSettings s;
    if (o.contains("kind"))
        s.kind = PlayerProfile::kindFromName(o.value("kind").toString());
    s.executable = o.value("executable").toString();
    s.fullscreen = o.value("fullscreen").toBool(s.fullscreen);
    s.play = o.value("play").toBool(s.play);
    s.closeAfterPlayback = o.value("closeAfterPlayback").toBool(s.closeAfterPlayback);
    s.newInstance = o.value("newInstance").toBool(s.newInstance);
    s.monitor = o.value("monitor").toInt(s.monitor);
    s.volume = o.value("volume").toInt(s.volume);
    s.mute = o.value("mute").toBool(s.mute);
    s.viewPreset = o.value("viewPreset").toInt(s.viewPreset);
    s.noFocus = o.value("noFocus").toBool(s.noFocus);
    s.audioLanguage = o.value("audioLanguage").toString();
    s.subtitleLanguage = o.value("subtitleLanguage").toString();
    s.extraArguments = o.value("extraArguments").toString();
    s.minimizeWhilePlaying = o.value("minimizeWhilePlaying").toBool(s.minimizeWhilePlaying);
    return s;
}

QJsonObject PlayerSettings::toJson() const
{
    return {{"kind", PlayerProfile::kindName(kind)}, {"executable", executable},
            {"fullscreen", fullscreen}, {"play", play}, {"closeAfterPlayback", closeAfterPlayback},
            {"newInstance", newInstance}, {"monitor", monitor}, {"volume", volume}, {"mute", mute},
            {"viewPreset", viewPreset}, {"noFocus", noFocus}, {"audioLanguage", audioLanguage},
            {"subtitleLanguage", subtitleLanguage}, {"extraArguments", extraArguments},
            {"minimizeWhilePlaying", minimizeWhilePlaying}};
}

namespace PlayerProfile {

QString kindName(PlayerSettings::Kind kind)
{
    return kind == PlayerSettings::Kind::Mpv ? QStringLiteral("mpv") : QStringLiteral("mpc-hc");
}

PlayerSettings::Kind kindFromName(const QString &name)
{
    if (name == QLatin1String("mpv"))
        return PlayerSettings::Kind::Mpv;
    if (name == QLatin1String("mpc-hc"))
        return PlayerSettings::Kind::MpcHc;
    return PlayerSettings::defaultKind();
}

QString displayName(PlayerSettings::Kind kind)
{
    return kind == PlayerSettings::Kind::Mpv ? QStringLiteral("mpv") : QStringLiteral("MPC-HC");
}

namespace {

// MPC-HC syntax: mpc-hc64.exe "file" /switch value ... (see Help > Command Line Switches)
QStringList mpcHcArguments(const PlayerSettings &s, const QString &file, int monitor)
{
    QStringList args{QDir::toNativeSeparators(file)};
    if (s.play)
        args << QStringLiteral("/play");
    if (s.play && s.closeAfterPlayback)
        args << QStringLiteral("/close"); // only works together with /play
    if (s.fullscreen)
        args << QStringLiteral("/fullscreen");
    if (s.newInstance)
        args << QStringLiteral("/new");
    if (monitor > 0)
        args << QStringLiteral("/monitor") << QString::number(monitor);
    if (s.volume >= 0)
        args << QStringLiteral("/volume") << QString::number(qBound(0, s.volume, 100));
    if (s.mute)
        args << QStringLiteral("/mute");
    if (s.viewPreset >= 1 && s.viewPreset <= 3)
        args << QStringLiteral("/viewpreset") << QString::number(s.viewPreset);
    if (s.noFocus)
        args << QStringLiteral("/nofocus");
    return args;
}

QStringList mpvArguments(const PlayerSettings &s, const QString &file, int monitor, const QString &ipc)
{
    QStringList args;
    if (!ipc.isEmpty())
        args << QStringLiteral("--input-ipc-server=%1").arg(ipc);
    if (s.fullscreen)
        args << QStringLiteral("--fs");
    if (monitor > 0) // mpv screens are 0-based
        args << QStringLiteral("--screen=%1").arg(monitor - 1)
             << QStringLiteral("--fs-screen=%1").arg(monitor - 1);
    if (s.volume >= 0)
        args << QStringLiteral("--volume=%1").arg(qBound(0, s.volume, 100));
    if (s.mute)
        args << QStringLiteral("--mute=yes");
    if (!s.audioLanguage.trimmed().isEmpty())
        args << QStringLiteral("--alang=%1").arg(s.audioLanguage.simplified().remove(QLatin1Char(' ')));
    if (!s.subtitleLanguage.trimmed().isEmpty())
        args << QStringLiteral("--slang=%1").arg(s.subtitleLanguage.simplified().remove(QLatin1Char(' ')));
    if (!s.closeAfterPlayback)
        args << QStringLiteral("--keep-open=yes");
    args << QStringLiteral("--") << file; // "--" protects file names starting with '-'
    return args;
}

QString firstExisting(const QStringList &candidates)
{
    for (const QString &path : candidates)
        if (!path.isEmpty() && QFileInfo(path).isFile())
            return QDir::toNativeSeparators(path);
    return QString();
}

QString registryMpcHc()
{
#ifdef Q_OS_WIN
    for (const char *root : {"HKEY_CURRENT_USER", "HKEY_LOCAL_MACHINE"}) {
        const QSettings reg(QStringLiteral("%1\\Software\\MPC-HC\\MPC-HC").arg(QLatin1String(root)),
                            QSettings::NativeFormat);
        const QString path = reg.value(QStringLiteral("ExePath")).toString();
        if (!path.isEmpty() && QFileInfo(path).isFile())
            return path;
    }
#endif
    return QString();
}

} // namespace

bool hasOwnIpcServer(const PlayerSettings &settings)
{
    return settings.extraArguments.contains(QLatin1String("--input-ipc-server"));
}

QStringList arguments(const PlayerSettings &settings, const QString &filePath, int monitorIndex,
                      const QString &ipcServer)
{
    const int monitor = settings.monitor > 0 ? settings.monitor : monitorIndex;
    const QString ipc = hasOwnIpcServer(settings) ? QString() : ipcServer;
    QStringList args = settings.kind == PlayerSettings::Kind::Mpv
                           ? mpvArguments(settings, filePath, monitor, ipc)
                           : mpcHcArguments(settings, filePath, monitor);
    const QStringList extra = QProcess::splitCommand(settings.extraArguments);
    if (settings.kind == PlayerSettings::Kind::Mpv) {
        const qsizetype sep = args.indexOf(QStringLiteral("--"));
        for (qsizetype i = 0; i < extra.size(); ++i)
            args.insert(sep + i, extra.at(i)); // options must come before "--"
    } else {
        args << extra;
    }
    return args;
}

QString findExecutable(const PlayerSettings &settings)
{
    if (!settings.executable.isEmpty() && QFileInfo(settings.executable).isFile())
        return QDir::toNativeSeparators(settings.executable);
    if (settings.kind == PlayerSettings::Kind::MpcHc) {
        const QString reg = registryMpcHc();
        if (!reg.isEmpty())
            return QDir::toNativeSeparators(reg);
        return firstExisting({QStringLiteral("C:/Program Files/MPC-HC/mpc-hc64.exe"),
                              QStringLiteral("C:/Program Files (x86)/MPC-HC/mpc-hc.exe"),
                              QStandardPaths::findExecutable(QStringLiteral("mpc-hc64")),
                              QStandardPaths::findExecutable(QStringLiteral("mpc-hc"))});
    }
    return firstExisting({QStandardPaths::findExecutable(QStringLiteral("mpv")),
                          QStringLiteral("C:/Program Files/mpv/mpv.exe")});
}

} // namespace PlayerProfile
