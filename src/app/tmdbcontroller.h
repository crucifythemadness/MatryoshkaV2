#pragma once

#include "appconfig.h"
#include "librarymodel.h"
#include "tmdbcache.h"
#include "tmdbservice.h"

#include <QObject>
#include <QPointer>
#include <QSet>
#include <QtQml/qqmlregistration.h>

// TMDB for QML: owns the cache (tmdb/, covers/) and the service, applies
// Settings > TMDB, matches new files after scans (auto match), refreshes data
// older than 150 days at start (6-month rule), and serves the Fix Match dialog.
class TmdbController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(AppConfig *appConfig READ appConfig WRITE setAppConfig NOTIFY wiringChanged)
    Q_PROPERTY(LibraryModel *library READ library WRITE setLibrary NOTIFY wiringChanged)
    Q_PROPERTY(bool usable READ usable NOTIFY settingsChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY progressChanged)
    Q_PROPERTY(int done READ done NOTIFY progressChanged)
    Q_PROPERTY(int total READ total NOTIFY progressChanged)

public:
    explicit TmdbController(QObject *parent = nullptr);

    AppConfig *appConfig() const { return m_config; }
    void setAppConfig(AppConfig *config);
    LibraryModel *library() const { return m_library; }
    void setLibrary(LibraryModel *library);

    bool usable() const { return m_settings.usable(); }
    bool busy() const { return m_service.busy(); }
    int done() const { return m_service.done(); }
    int total() const { return m_service.total(); }

    Q_INVOKABLE void matchMissing();                  // files never tried
    Q_INVOKABLE void matchAllAgain();                 // every automatically matched file
    Q_INVOKABLE void refreshAll();                    // re-fetch data and posters
    Q_INVOKABLE void fixMatch(const QString &fileId, int tmdbId);
    Q_INVOKABLE void clearMatch(const QString &fileId); // "not on TMDB": no automatic matching
    Q_INVOKABLE void search(const QString &query, int year);   // -> searchFinished
    Q_INVOKABLE void verifyKey();                               // -> keyVerified
    Q_INVOKABLE void cancel();
    Q_INVOKABLE QString imageUrl(const QString &path, const QString &size) const;

signals:
    void wiringChanged();
    void settingsChanged();
    void progressChanged();
    void message(const QString &text, bool isError);
    void searchFinished(const QVariantList &results, const QString &error);
    void keyVerified(bool ok, const QString &message);

private:
    void applySettings();
    void onMatched(const QString &fileId, int tmdbId);
    void onBatchProgress();
    void startUp();

    TmdbCache m_cache;
    TmdbService m_service;
    TmdbSettings m_settings;
    QPointer<AppConfig> m_config;
    QPointer<LibraryModel> m_library;
    QSet<QString> m_manualPending;      // fileIds of running "Fix match" requests
    int m_batchManual = 0;              // "Fix match" jobs in the current batch
    bool m_summaryShown = false;
    bool m_keyRejected = false;         // TMDB answered 401; reset when the key changes
    bool m_started = false;
};
