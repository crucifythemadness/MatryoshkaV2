#include "appconfig.h"
#include "paths.h"

#include <QDir>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

class TestAppConfig : public QObject
{
    Q_OBJECT
private slots:
    void defaults();
    void settersPersistImmediately();
    void layoutSetsAreSeparate();
    void fontScaleIsClamped();
    void unknownSectionsSurvive();
    void dataDirOverride();
    void resetKeepsWindowAndTmdbKey();
};

void TestAppConfig::resetKeepsWindowAndTmdbKey()
{
    QTemporaryDir dir;
    AppConfig cfg(dir.filePath("config.json"));
    cfg.setStartFullscreen(false);
    cfg.setFullscreenKeepTaskbar(false);
    cfg.setFontScale(1.4);
    cfg.saveWindowGeometry(10, 20, 1600, 900, "DISPLAY1");
    cfg.setLayoutValue(false, "detailsPane", 500);
    cfg.setSectionValue("tmdb", "apiKey", "secret");
    cfg.setSectionValue("tmdb", "enabled", true);
    cfg.setSectionValue("tmdb", "language", "fr-FR");
    cfg.setSectionValue("player", "fullscreen", false);

    cfg.resetOptions();
    QVERIFY(cfg.startFullscreen());
    QVERIFY(cfg.fullscreenKeepTaskbar());
    QCOMPARE(cfg.fontScale(), 1.0);
    QCOMPARE(cfg.windowGeometry().value("width").toInt(), 1600);
    QCOMPARE(cfg.layoutValue(false, "detailsPane", 0), 500);
    QCOMPARE(cfg.sectionValue("tmdb", "apiKey").toString(), QStringLiteral("secret"));
    QVERIFY(cfg.sectionValue("tmdb", "enabled").toBool());
    QCOMPARE(cfg.sectionValue("tmdb", "language"), AppConfig::defaultSection("tmdb").value("language").toVariant());
    QCOMPARE(cfg.sectionValue("player", "fullscreen"), AppConfig::defaultSection("player").value("fullscreen").toVariant());
    QCOMPARE(AppConfig(dir.filePath("config.json")).fontScale(), 1.0);   // persisted
}

void TestAppConfig::dataDirOverride()
{
    QTemporaryDir dir;
    qputenv("MATRYOSHKA_DATA_DIR", dir.path().toLocal8Bit());
    QCOMPARE(QDir(Paths::dataDir()).canonicalPath(), QDir(dir.path()).canonicalPath());
    QVERIFY(Paths::libraryFile().startsWith(Paths::dataDir()));
    qunsetenv("MATRYOSHKA_DATA_DIR");
    QVERIFY(QDir(Paths::dataDir()).canonicalPath() != QDir(dir.path()).canonicalPath());
}

void TestAppConfig::defaults()
{
    QTemporaryDir dir;
    AppConfig cfg(dir.filePath("config.json"));
    QVERIFY(cfg.startFullscreen());
    QVERIFY(cfg.fullscreenKeepTaskbar());   // the taskbar stays reachable by default
    QCOMPARE(cfg.startMode(), QStringLiteral("library"));
    QCOMPARE(cfg.fontScale(), 1.0);
    QCOMPARE(cfg.layoutValue(false, "foldersPanel", 360), 360);
    QCOMPARE(cfg.sectionValue("scan", "pollSeconds").toInt(), 5);
}

void TestAppConfig::settersPersistImmediately()
{
    QTemporaryDir dir;
    const QString file = dir.filePath("config.json");
    {
        AppConfig cfg(file);
        QSignalSpy spy(&cfg, &AppConfig::generalChanged);
        cfg.setStartFullscreen(false);
        cfg.setStartMode("mediacenter");
        cfg.setFullscreenKeepTaskbar(false);
        cfg.saveWindowGeometry(10, 20, 1600, 900, "DISPLAY1");
        QCOMPARE(spy.count(), 3);
    }
    AppConfig reloaded(file);
    QVERIFY(!reloaded.startFullscreen());
    QVERIFY(!reloaded.fullscreenKeepTaskbar());
    QCOMPARE(reloaded.startMode(), QStringLiteral("mediacenter"));
    QCOMPARE(reloaded.windowGeometry().value("width").toInt(), 1600);
    QCOMPARE(reloaded.windowGeometry().value("screen").toString(), QStringLiteral("DISPLAY1"));
}

void TestAppConfig::layoutSetsAreSeparate()
{
    QTemporaryDir dir;
    const QString file = dir.filePath("config.json");
    {
        AppConfig cfg(file);
        cfg.setLayoutValue(false, "foldersPanel", 300);
        cfg.setLayoutValue(true, "foldersPanel", 420);
    }
    AppConfig reloaded(file);
    QCOMPARE(reloaded.layoutValue(false, "foldersPanel", 0), 300);
    QCOMPARE(reloaded.layoutValue(true, "foldersPanel", 0), 420);
}

void TestAppConfig::fontScaleIsClamped()
{
    QTemporaryDir dir;
    AppConfig cfg(dir.filePath("config.json"));
    cfg.setFontScale(5.0);
    QCOMPARE(cfg.fontScale(), AppConfig::kMaxFontScale);
    cfg.setFontScale(0.1);
    QCOMPARE(cfg.fontScale(), AppConfig::kMinFontScale);
    cfg.setFontScale(1.234);
    QCOMPARE(cfg.fontScale(), 1.23);
}

void TestAppConfig::unknownSectionsSurvive()
{
    QTemporaryDir dir;
    const QString file = dir.filePath("config.json");
    {
        AppConfig cfg(file);
        cfg.setSection("player", QJsonObject{{"mpcPath", "C:/x/mpc-hc64.exe"}});
        cfg.setFontScale(1.2);
    }
    AppConfig reloaded(file);
    QCOMPARE(reloaded.section("player").value("mpcPath").toString(), QStringLiteral("C:/x/mpc-hc64.exe"));
}

QTEST_GUILESS_MAIN(TestAppConfig)
#include "tst_appconfig.moc"
