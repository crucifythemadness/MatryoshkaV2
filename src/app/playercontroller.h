#pragma once

#include "appconfig.h"
#include "librarymodel.h"
#include "mpvipcwatcher.h"
#include "playerprofile.h"

#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QProcess>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// Starts the external player (MPC-HC / mpv) for a library file with the
// switches from Settings > Player, and records the play in the library.
// The player runs as a child process so MatryoshkaV2 notices when it ends
// (to restore its window); it is never killed when MatryoshkaV2 closes.
class PlayerController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(AppConfig *appConfig MEMBER m_config NOTIFY wiringChanged)
    Q_PROPERTY(LibraryModel *library MEMBER m_library NOTIFY wiringChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)

public:
    explicit PlayerController(QObject *parent = nullptr);
    ~PlayerController() override;

    bool playing() const { return m_process && m_process->state() != QProcess::NotRunning; }

    // `screenName`: screen MatryoshkaV2 is on (for "same monitor").
    Q_INVOKABLE bool play(const QString &fileId, const QString &screenName);

    // For Settings > Player.
    Q_INVOKABLE QString detectedExecutable() const;
    Q_INVOKABLE QString commandPreview(const QString &screenName) const;
    Q_INVOKABLE QString playerName() const;
    Q_INVOKABLE QString localPath(const QUrl &url) const;

signals:
    void wiringChanged();
    void playingChanged();
    void message(const QString &text, bool isError);
    void playbackStarted(const QString &fileId);
    // Playback is over and MatryoshkaV2 should come back: the player process
    // ended and no window of that player is left (if it handed the file to an
    // already running instance, that window is waited for). See onFinished().
    void playbackFinished();
    // "Minimize while playing": the player window is up (or the fallback
    // timeout passed), MatryoshkaV2 should step aside now.
    void minimizeRequested();

private:
    static constexpr int kWatchPollMs = 250;
    static constexpr int kSettleMs = 500;       // let the player go full screen first
    static constexpr int kWatchTimeoutMs = 10000;
    static constexpr int kHandOverSeconds = 5;  // mpv: shorter runs = handed over

    PlayerSettings settings() const;
    static int monitorIndex(const QString &screenName);
    bool startProcess(const QString &exe, const QStringList &args);
    void onFinished();

    // Minimize watch: MPC-HC by window enumeration, mpv by its IPC channel.
    void startMinimizeWatch(const QString &exeFileName, const QString &ipcServer);
    void onWatchTick();
    void onPlayerWindowSeen();
    void stopMinimizeWatch();
    void onExitPollTick();

    QPointer<AppConfig> m_config;
    QPointer<LibraryModel> m_library;
    QProcess *m_process = nullptr;
    QElapsedTimer m_runTime;

    QTimer m_watchPoll;
    QTimer m_settle;
    QElapsedTimer m_watchClock;
    QString m_watchExe;                 // empty = no window enumeration (mpv / other OS)
    QPointer<MpvIpcWatcher> m_ipc;
    bool m_watching = false;

    QString m_playerExe;                // MPC-HC file name of the running player
    QTimer m_exitPoll;                  // waits for a taken-over player window to close
};
