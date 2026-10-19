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
}

QTEST_GUILESS_MAIN(TestPlayerProfile)
#include "tst_playerprofile.moc"
