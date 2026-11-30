#include "mediafile.h"
#include "playerprofile.h"

#include <QDir>
#include <QTest>

class TestPlayerProfile : public QObject
{
    Q_OBJECT
private slots:
    void mpcHcDefaults();
    void mpcHcAllSwitches();
    void mpvArguments();
    void extraArgumentsAreSplit();
    void settingsRoundTrip();
    void playStatePersists();
    void mpvStartPosition();
    void embeddedKindRoundTrip();
    void embeddedOptions();
    void avOptionsDefaults();
    void avOptionsDecode();
    void avOptionsExplicit();
    void avSettingsRoundTrip();
};

namespace {

// What Settings > Audio & Video adds to an external mpv by default.
const QStringList kAvDefaults{"--audio-spdif=ac3,eac3,dts,dts-hd,truehd", "--audio-exclusive=yes",
                              "--audio-channels=auto", "--hwdec=auto-safe"};

using Opt = QPair<QString, QString>;

QString optionValue(const QList<Opt> &opts, const QString &name)
{
    for (const Opt &o : opts)
        if (o.first == name)
            return o.second;
    return QStringLiteral("<unset>");
}

} // namespace

void TestPlayerProfile::mpcHcDefaults()
{
    PlayerSettings s;
    s.kind = PlayerSettings::Kind::MpcHc;
    const QStringList args = PlayerProfile::arguments(s, "D:/Movies/Heat (1995)/Heat.mkv", 2);
    // MPC-HC gets the path in the OS's own separators (Windows: '\').
    QCOMPARE(args, QStringList({QDir::toNativeSeparators("D:/Movies/Heat (1995)/Heat.mkv"), "/play", "/close", "/fullscreen",
                                "/monitor", "2"}));
}

void TestPlayerProfile::mpcHcAllSwitches()
{
    PlayerSettings s;
    s.kind = PlayerSettings::Kind::MpcHc;
    s.play = false;              // /close needs /play, so it must be dropped
    s.fullscreen = false;
    s.newInstance = true;
    s.monitor = 3;               // explicit monitor wins over the app's screen
    s.volume = 150;              // clamped
    s.mute = true;
    s.viewPreset = 1;
    s.noFocus = true;
    const QStringList args = PlayerProfile::arguments(s, "C:/a.mkv", 1);
    QCOMPARE(args, QStringList({QDir::toNativeSeparators("C:/a.mkv"), "/new", "/monitor", "3", "/volume", "100", "/mute",
                                "/viewpreset", "1", "/nofocus"}));
}

void TestPlayerProfile::mpvArguments()
{
    PlayerSettings s;
    s.kind = PlayerSettings::Kind::Mpv;
    s.volume = 70;
    s.audioLanguage = "de, en";
    s.subtitleLanguage = "de";
    const QStringList args = PlayerProfile::arguments(s, "/media/x/-odd name.mkv", 2);
    QCOMPARE(args, QStringList({"--fs", "--screen=1", "--fs-screen=1", "--volume=70", "--alang=de,en",
                                "--slang=de"}) + kAvDefaults + QStringList({"--", "/media/x/-odd name.mkv"}));
}

void TestPlayerProfile::extraArgumentsAreSplit()
{
    PlayerSettings s;
    s.kind = PlayerSettings::Kind::Mpv;
    s.fullscreen = false;
    s.extraArguments = "--hwdec=auto --title=\"My Movie\"";
    QCOMPARE(PlayerProfile::arguments(s, "f.mkv", 0),
             kAvDefaults + QStringList({"--hwdec=auto", "--title=My Movie", "--", "f.mkv"}));

    s.kind = PlayerSettings::Kind::MpcHc;
    s.play = false;
    s.extraArguments = "/shaderpreset \"Sharpen Complex\"";
    QCOMPARE(PlayerProfile::arguments(s, "C:/f.mkv", 0),
             QStringList({QDir::toNativeSeparators("C:/f.mkv"), "/shaderpreset", "Sharpen Complex"}));
}

void TestPlayerProfile::settingsRoundTrip()
{
    PlayerSettings s;
    s.kind = PlayerSettings::Kind::Mpv;
    s.executable = "/usr/bin/mpv";
    s.monitor = 2;
    s.volume = 40;
    s.minimizeWhilePlaying = false;
    const PlayerSettings t = PlayerSettings::fromJson(s.toJson());
    QCOMPARE(t.kind, PlayerSettings::Kind::Mpv);
    QCOMPARE(t.executable, s.executable);
    QCOMPARE(t.monitor, 2);
    QCOMPARE(t.volume, 40);
    QVERIFY(!t.minimizeWhilePlaying);
    QVERIFY(PlayerSettings::fromJson({}).fullscreen); // defaults
}

void TestPlayerProfile::playStatePersists()
{
    MediaFile f;
    f.id = "x";
    f.playCount = 3;
    f.lastPlayedAt = QDateTime(QDate(2026, 10, 18), QTime(20, 15, 30, 123), QTimeZone::UTC);
    const MediaFile g = MediaFile::fromJson(f.toJson());
    QCOMPARE(g.playCount, 3);
    QCOMPARE(g.lastPlayedAt, f.lastPlayedAt);
    QCOMPARE(g.resumeMs, qint64(0));
    QVERIFY(!f.toJson().contains("resume"));   // only written when there is a position

    f.resumeMs = 4321500;
    QCOMPARE(MediaFile::fromJson(f.toJson()).resumeMs, qint64(4321500));
    MediaFile rescanned;
    rescanned.copyUserStateFrom(f);
    QCOMPARE(rescanned.resumeMs, qint64(4321500));   // kept across a rescan
}

void TestPlayerProfile::mpvStartPosition()
{
    PlayerSettings s;
    s.kind = PlayerSettings::Kind::Mpv;
    s.fullscreen = false;
    QCOMPARE(PlayerProfile::arguments(s, "f.mkv", 0, QString(), 4321500),
             QStringList({"--start=4321.5"}) + kAvDefaults + QStringList({"--", "f.mkv"}));
    QCOMPARE(PlayerProfile::arguments(s, "f.mkv", 0, QString(), 120000),
             QStringList({"--start=120"}) + kAvDefaults + QStringList({"--", "f.mkv"}));
    s.kind = PlayerSettings::Kind::MpcHc;   // MPC-HC remembers positions itself
    s.play = false;
    QCOMPARE(PlayerProfile::arguments(s, "C:/f.mkv", 0, QString(), 120000),
             QStringList({QDir::toNativeSeparators("C:/f.mkv")}));
}

void TestPlayerProfile::embeddedKindRoundTrip()
{
    PlayerSettings s;
    s.kind = PlayerSettings::Kind::MpvEmbedded;
    QCOMPARE(s.toJson().value("kind").toString(), QStringLiteral("mpv-embedded"));
    QCOMPARE(PlayerSettings::fromJson(s.toJson()).kind, PlayerSettings::Kind::MpvEmbedded);
    QCOMPARE(PlayerProfile::displayName(s.kind), QStringLiteral("mpv (integrated)"));
    QVERIFY(PlayerProfile::findExecutable(s).isEmpty());
}

void TestPlayerProfile::embeddedOptions()
{
    PlayerSettings s;
    s.kind = PlayerSettings::Kind::MpvEmbedded;
    s.volume = 70;
    s.mute = true;
    s.audioLanguage = "de, en";
    s.extraArguments = "--hwdec=d3d11va --deband --no-sub-auto video.mkv";
    QStringList ignored;
    const auto opts = PlayerProfile::embeddedOptions(s, &ignored);
    QVERIFY(opts.contains(qMakePair(QStringLiteral("keep-open"), QStringLiteral("yes"))));
    QVERIFY(opts.contains(qMakePair(QStringLiteral("input-default-bindings"), QStringLiteral("no"))));
    QVERIFY(opts.contains(qMakePair(QStringLiteral("volume"), QStringLiteral("70"))));
    QVERIFY(opts.contains(qMakePair(QStringLiteral("mute"), QStringLiteral("yes"))));
    QVERIFY(opts.contains(qMakePair(QStringLiteral("alang"), QStringLiteral("de,en"))));
    QVERIFY(opts.contains(qMakePair(QStringLiteral("deband"), QStringLiteral("yes"))));
    QVERIFY(opts.contains(qMakePair(QStringLiteral("sub-auto"), QStringLiteral("no"))));
    // The user's hwdec comes after the default, so it is the one applied.
    QCOMPARE(opts.last(), qMakePair(QStringLiteral("sub-auto"), QStringLiteral("no")));
    QVERIFY(opts.indexOf(qMakePair(QStringLiteral("hwdec"), QStringLiteral("d3d11va")))
            > opts.indexOf(qMakePair(QStringLiteral("hwdec"), QStringLiteral("auto-safe"))));
    QCOMPARE(ignored, QStringList({"video.mkv"}));

    // Extra arguments also override the Audio & Video settings.
    s.extraArguments = "--audio-spdif=ac3";
    const auto over = PlayerProfile::embeddedOptions(s);
    QVERIFY(over.indexOf(Opt{"audio-spdif", "ac3"}) > over.indexOf(Opt{"audio-spdif", "ac3,eac3,dts,dts-hd,truehd"}));
}

void TestPlayerProfile::avOptionsDefaults()
{
    const PlayerSettings s;
    const auto opts = PlayerProfile::avOptions(s);
    QCOMPARE(opts, QList<Opt>({{"audio-spdif", "ac3,eac3,dts,dts-hd,truehd"}, {"audio-exclusive", "yes"},
                               {"audio-channels", "auto"}, {"hwdec", "auto-safe"}}));
}

void TestPlayerProfile::avOptionsDecode()
{
    PlayerSettings s;
    s.audioOutput = "decode";
    s.audioExclusive = false;
    s.audioChannels = "5.1";
    s.audioDelayMs = -120;
    s.audioDevice = "wasapi/{abc}";
    s.hwdec = "bogus";              // unknown values fall back
    s.videoQuality = "high";
    s.deband = true;
    const auto opts = PlayerProfile::avOptions(s);
    QCOMPARE(optionValue(opts, "audio-spdif"), QStringLiteral("<unset>"));
    QCOMPARE(optionValue(opts, "audio-exclusive"), QStringLiteral("<unset>"));
    QCOMPARE(optionValue(opts, "audio-channels"), QStringLiteral("5.1,stereo"));
    QCOMPARE(optionValue(opts, "audio-delay"), QStringLiteral("-0.12"));
    QCOMPARE(optionValue(opts, "audio-device"), QStringLiteral("wasapi/{abc}"));
    QCOMPARE(optionValue(opts, "hwdec"), QStringLiteral("auto-safe"));
    QCOMPARE(optionValue(opts, "scale"), QStringLiteral("ewa_lanczossharp"));
    QCOMPARE(optionValue(opts, "deband"), QStringLiteral("yes"));
    QCOMPARE(optionValue(opts, "deinterlace"), QStringLiteral("<unset>"));

    // Passthrough with a hand-edited list: unknown codecs and duplicates go.
    s.audioOutput = "passthrough";
    s.audioPassthrough = "dts, mp3,dts,truehd";
    QCOMPARE(optionValue(PlayerProfile::avOptions(s), "audio-spdif"), QStringLiteral("dts,truehd"));
    s.audioPassthrough = "";   // nothing to pass through = decode
    QCOMPARE(optionValue(PlayerProfile::avOptions(s), "audio-spdif"), QStringLiteral("<unset>"));
}

void TestPlayerProfile::avOptionsExplicit()
{
    // The integrated mpv keeps running, so "off" must be set explicitly.
    PlayerSettings s;
    s.audioOutput = "decode";
    s.audioExclusive = false;
    const auto opts = PlayerProfile::avOptions(s, true);
    QCOMPARE(optionValue(opts, "audio-spdif"), QString());
    QCOMPARE(optionValue(opts, "audio-exclusive"), QStringLiteral("no"));
    QCOMPARE(optionValue(opts, "audio-device"), QStringLiteral("auto"));
    QCOMPARE(optionValue(opts, "audio-delay"), QStringLiteral("0"));
    QCOMPARE(optionValue(opts, "scale"), QStringLiteral("lanczos"));
    QCOMPARE(optionValue(opts, "deband"), QStringLiteral("no"));
    QCOMPARE(optionValue(opts, "deinterlace"), QStringLiteral("no"));
    // embeddedOptions uses the explicit form.
    QCOMPARE(optionValue(PlayerProfile::embeddedOptions(s), "deband"), QStringLiteral("no"));
}

void TestPlayerProfile::avSettingsRoundTrip()
{
    PlayerSettings s;
    s.audioOutput = "decode";
    s.audioPassthrough = "ac3,dts";
    s.audioExclusive = false;
    s.audioDevice = "pipewire/hdmi";
    s.audioChannels = "7.1";
    s.audioDelayMs = 250;
    s.hwdec = "no";
    s.videoQuality = "high";
    s.deband = true;
    s.deinterlace = true;
    const PlayerSettings t = PlayerSettings::fromJson(s.toJson());
    QCOMPARE(t.audioOutput, s.audioOutput);
    QCOMPARE(t.audioPassthrough, s.audioPassthrough);
    QCOMPARE(t.audioExclusive, false);
    QCOMPARE(t.audioDevice, s.audioDevice);
    QCOMPARE(t.audioChannels, s.audioChannels);
    QCOMPARE(t.audioDelayMs, 250);
    QCOMPARE(t.hwdec, s.hwdec);
    QCOMPARE(t.videoQuality, s.videoQuality);
    QVERIFY(t.deband && t.deinterlace);

    // An old config.json without the new keys gets passthrough.
    const PlayerSettings old = PlayerSettings::fromJson({{"kind", "mpv-embedded"}});
    QCOMPARE(old.audioOutput, QStringLiteral("passthrough"));
    QVERIFY(old.audioExclusive);
}

QTEST_GUILESS_MAIN(TestPlayerProfile)
#include "tst_playerprofile.moc"
