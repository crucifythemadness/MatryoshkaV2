#include "playerprofile.h"

#include <QDir>
#include <QFileInfo>
#include <QHash>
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
    s.audioOutput = o.value("audioOutput").toString(s.audioOutput);
    s.audioPassthrough = o.value("audioPassthrough").toString(s.audioPassthrough);
    s.audioExclusive = o.value("audioExclusive").toBool(s.audioExclusive);
    s.audioDevice = o.value("audioDevice").toString(s.audioDevice);
    s.audioChannels = o.value("audioChannels").toString(s.audioChannels);
    s.audioDelayMs = o.value("audioDelayMs").toInt(s.audioDelayMs);
    s.hwdec = o.value("hwdec").toString(s.hwdec);
    s.videoQuality = o.value("videoQuality").toString(s.videoQuality);
    s.deband = o.value("deband").toBool(s.deband);
    s.deinterlace = o.value("deinterlace").toBool(s.deinterlace);
    return s;
}

QJsonObject PlayerSettings::toJson() const
{
    return {{"kind", PlayerProfile::kindName(kind)}, {"executable", executable},
            {"fullscreen", fullscreen}, {"play", play}, {"closeAfterPlayback", closeAfterPlayback},
            {"newInstance", newInstance}, {"monitor", monitor}, {"volume", volume}, {"mute", mute},
            {"viewPreset", viewPreset}, {"noFocus", noFocus}, {"audioLanguage", audioLanguage},
            {"subtitleLanguage", subtitleLanguage}, {"extraArguments", extraArguments},
            {"minimizeWhilePlaying", minimizeWhilePlaying}, {"audioOutput", audioOutput},
            {"audioPassthrough", audioPassthrough}, {"audioExclusive", audioExclusive},
            {"audioDevice", audioDevice}, {"audioChannels", audioChannels},
            {"audioDelayMs", audioDelayMs}, {"hwdec", hwdec}, {"videoQuality", videoQuality},
            {"deband", deband}, {"deinterlace", deinterlace}};
}

namespace PlayerProfile {

QString kindName(PlayerSettings::Kind kind)
{
    switch (kind) {
    case PlayerSettings::Kind::Mpv: return QStringLiteral("mpv");
    case PlayerSettings::Kind::MpvEmbedded: return QStringLiteral("mpv-embedded");
    case PlayerSettings::Kind::MpcHc: break;
    }
    return QStringLiteral("mpc-hc");
}

PlayerSettings::Kind kindFromName(const QString &name)
{
    if (name == QLatin1String("mpv"))
        return PlayerSettings::Kind::Mpv;
    if (name == QLatin1String("mpv-embedded"))
        return PlayerSettings::Kind::MpvEmbedded;
    if (name == QLatin1String("mpc-hc"))
        return PlayerSettings::Kind::MpcHc;
    return PlayerSettings::defaultKind();
}

QString displayName(PlayerSettings::Kind kind)
{
    switch (kind) {
    case PlayerSettings::Kind::Mpv: return QStringLiteral("mpv");
    case PlayerSettings::Kind::MpvEmbedded: return QStringLiteral("mpv (integrated)");
    case PlayerSettings::Kind::MpcHc: break;
    }
    return QStringLiteral("MPC-HC");
}

QList<QPair<QString, QString>> avOptions(const PlayerSettings &s, bool explicitDefaults)
{
    using Opt = QPair<QString, QString>;
    QList<Opt> opts;
    const bool all = explicitDefaults;
    // Only known codecs reach mpv: a hand-edited config.json must not turn
    // into an option string mpv rejects (and then plays without sound).
    static const QStringList known{"ac3", "eac3", "dts", "dts-hd", "truehd"};
    QStringList spdif;
    for (const QString &c : s.audioPassthrough.split(QLatin1Char(','), Qt::SkipEmptyParts))
        if (known.contains(c.trimmed()) && !spdif.contains(c.trimmed()))
            spdif << c.trimmed();
    const bool passthrough = s.audioOutput == QLatin1String("passthrough") && !spdif.isEmpty();
    if (passthrough || all)
        opts << Opt{"audio-spdif", passthrough ? spdif.join(QLatin1Char(',')) : QString()};
    if (s.audioExclusive || all)
        opts << Opt{"audio-exclusive", s.audioExclusive ? "yes" : "no"};
    const QString device = s.audioDevice.isEmpty() ? QStringLiteral("auto") : s.audioDevice;
    if (device != QLatin1String("auto") || all)
        opts << Opt{"audio-device", device};
    // mpv's default "auto-safe" may fall back to stereo on Windows; "auto"
    // uses every layout the device offers. Fallbacks follow the choice.
    static const QHash<QString, QString> channels{
        {"auto", "auto"}, {"7.1", "7.1,5.1,stereo"}, {"5.1", "5.1,stereo"}, {"stereo", "stereo"}};
    opts << Opt{"audio-channels", channels.value(s.audioChannels, QStringLiteral("auto"))};
    if (s.audioDelayMs != 0 || all)
        opts << Opt{"audio-delay", QString::number(qBound(-5000, s.audioDelayMs, 5000) / 1000.0, 'g', 6)};
    static const QStringList hwdecs{"auto-safe", "auto-copy", "no"};
    opts << Opt{"hwdec", hwdecs.contains(s.hwdec) ? s.hwdec : QStringLiteral("auto-safe")};
    // Scalers instead of "profile=high-quality": a profile cannot be undone on
    // a running mpv, single options can (the integrated player keeps running).
    const bool high = s.videoQuality == QLatin1String("high");
    if (high || all) {
        opts << Opt{"scale", high ? "ewa_lanczossharp" : "lanczos"}
             << Opt{"cscale", high ? "ewa_lanczossharp" : "lanczos"}
             << Opt{"dscale", high ? "mitchell" : "hermite"};
    }
    if (s.deband || all)
        opts << Opt{"deband", s.deband ? "yes" : "no"};
    if (s.deinterlace || all)
        opts << Opt{"deinterlace", s.deinterlace ? "yes" : "no"};
    return opts;
}

namespace {

// "4321.5" - mpv accepts fractional seconds; whole milliseconds are plenty.
QString startSeconds(qint64 ms)
{
    return QString::number(double(ms) / 1000.0, 'g', 15);
}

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

QStringList mpvArguments(const PlayerSettings &s, const QString &file, int monitor, const QString &ipc,
                         qint64 startMs)
{
    QStringList args;
    if (!ipc.isEmpty())
        args << QStringLiteral("--input-ipc-server=%1").arg(ipc);
    if (startMs > 0)
        args << QStringLiteral("--start=%1").arg(startSeconds(startMs));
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
    for (const auto &opt : avOptions(s))
        args << QStringLiteral("--%1=%2").arg(opt.first, opt.second);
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
                      const QString &ipcServer, qint64 startMs)
{
    const int monitor = settings.monitor > 0 ? settings.monitor : monitorIndex;
    const QString ipc = hasOwnIpcServer(settings) ? QString() : ipcServer;
    QStringList args = settings.kind == PlayerSettings::Kind::Mpv
                           ? mpvArguments(settings, filePath, monitor, ipc, startMs)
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

namespace {

// "--hwdec=d3d11va" -> {hwdec, d3d11va}, "--deband" -> {deband, yes},
// "--no-osd-bar" -> {osd-bar, no}. Anything else is not an option.
bool parseOption(const QString &arg, QPair<QString, QString> *out)
{
    if (!arg.startsWith(QLatin1String("--")) || arg.size() < 3)
        return false;
    const QString body = arg.mid(2);
    const qsizetype eq = body.indexOf(QLatin1Char('='));
    if (eq == 0)
        return false;
    if (eq > 0)
        *out = {body.left(eq), body.mid(eq + 1)};
    else if (body.startsWith(QLatin1String("no-")) && body.size() > 3)
        *out = {body.mid(3), QStringLiteral("no")};
    else
        *out = {body, QStringLiteral("yes")};
    return true;
}

} // namespace

QList<QPair<QString, QString>> embeddedOptions(const PlayerSettings &s, QStringList *ignored)
{
    // MatryoshkaV2 draws the controls and handles the keys; mpv's own OSC and
    // key bindings would fight with them. keep-open: the view decides what
    // happens at the end ("close when the movie ends").
    QList<QPair<QString, QString>> opts{
        {QStringLiteral("keep-open"), QStringLiteral("yes")},
        {QStringLiteral("osc"), QStringLiteral("no")},
        {QStringLiteral("input-default-bindings"), QStringLiteral("no")},
        {QStringLiteral("input-vo-keyboard"), QStringLiteral("no")},
        {QStringLiteral("osd-level"), QStringLiteral("0")},
        {QStringLiteral("terminal"), QStringLiteral("no")},
    };
    opts << avOptions(s, true);   // explicit "off" values, see MpvItem::applyOptions
    if (s.volume >= 0)
        opts.append({QStringLiteral("volume"), QString::number(qBound(0, s.volume, 100))});
    if (s.mute)
        opts.append({QStringLiteral("mute"), QStringLiteral("yes")});
    if (!s.audioLanguage.trimmed().isEmpty())
        opts.append({QStringLiteral("alang"), s.audioLanguage.simplified().remove(QLatin1Char(' '))});
    if (!s.subtitleLanguage.trimmed().isEmpty())
        opts.append({QStringLiteral("slang"), s.subtitleLanguage.simplified().remove(QLatin1Char(' '))});
    for (const QString &arg : QProcess::splitCommand(s.extraArguments)) {
        QPair<QString, QString> opt;
        if (parseOption(arg, &opt))
            opts.append(opt);   // later entries win, so the user can override the defaults
        else if (ignored)
            ignored->append(arg);
    }
    return opts;
}

QString findExecutable(const PlayerSettings &settings)
{
    if (settings.kind == PlayerSettings::Kind::MpvEmbedded)
        return QString();   // libmpv, see LibMpv::loadedFrom()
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
