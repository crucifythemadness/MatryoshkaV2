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
};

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
                                "--slang=de", "--", "/media/x/-odd name.mkv"}));
}

void TestPlayerProfile::extraArgumentsAreSplit()
{
    PlayerSettings s;
    s.kind = PlayerSettings::Kind::Mpv;
    s.fullscreen = false;
    s.extraArguments = "--hwdec=auto --title=\"My Movie\"";
    QCOMPARE(PlayerProfile::arguments(s, "f.mkv", 0),
             QStringList({"--hwdec=auto", "--title=My Movie", "--", "f.mkv"}));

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
             QStringList({"--start=4321.5", "--", "f.mkv"}));
    QCOMPARE(PlayerProfile::arguments(s, "f.mkv", 0, QString(), 120000),
             QStringList({"--start=120", "--", "f.mkv"}));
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
}

QTEST_GUILESS_MAIN(TestPlayerProfile)
#include "tst_playerprofile.moc"
