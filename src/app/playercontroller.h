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

// Plays a library file with the player from Settings > Player and records the
// play in the library.
//  * MPC-HC / mpv: external process with the configured switches. It runs as a
//    child process so MatryoshkaV2 notices when it ends (to restore its
//    window); it is never killed when MatryoshkaV2 closes. mpv reports its
//    position over IPC when it quits (resume, playerresume.cpp).
//  * mpv integrated: no process; embeddedPlayRequested() makes Main.qml open
//    the PlayerView (MpvItem), which reports back via embeddedStopped().
class PlayerController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(AppConfig *appConfig MEMBER m_config NOTIFY wiringChanged)
    Q_PROPERTY(LibraryModel *library MEMBER m_library NOTIFY wiringChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)
    // Settings > Audio & Video: [{name, description}, ...] from libmpv.
    Q_PROPERTY(QVariantList audioDevices READ audioDevices NOTIFY audioDevicesChanged)

public:
    explicit PlayerController(QObject *parent = nullptr);
    ~PlayerController() override;

    bool playing() const { return m_process && m_process->state() != QProcess::NotRunning; }

    // `screenName`: screen MatryoshkaV2 is on (for "same monitor").
    // `startMs` > 0 resumes there (mpv kinds only).
    Q_INVOKABLE bool play(const QString &fileId, const QString &screenName, double startMs = 0);

    // Resume: {offer: bool, resumeMs, time: "1:12:05"}. Offered only for the
    // mpv kinds (MPC-HC remembers positions itself) and by ResumePolicy.
    Q_INVOKABLE QVariantMap resumeOffer(const QString &fileId) const;
    // The integrated player stopped (Stop, end, or the app closing).
    Q_INVOKABLE void embeddedStopped(const QString &fileId, double positionMs, double durationMs);

    // For Settings > Player.
    Q_INVOKABLE QString detectedExecutable() const;
    Q_INVOKABLE QString commandPreview(const QString &screenName) const;
    Q_INVOKABLE QString playerName() const;
    Q_INVOKABLE QString localPath(const QUrl &url) const;
    Q_INVOKABLE QString libmpvVersion() const;          // "" = libmpv not found
    // false until MatryoshkaV2 was restarted after choosing "mpv integrated"
    // (it needs the OpenGL scene graph, chosen in main.cpp at start-up).
    Q_INVOKABLE bool embeddedReady() const;
    // Integrated player: [[name, value], ...] for MpvItem, and the extra
    // arguments that are not "--option" entries.
    Q_INVOKABLE QVariantList embeddedOptions() const;
    Q_INVOKABLE QStringList ignoredEmbeddedArguments() const;

    QVariantList audioDevices() const { return m_audioDevices; }
    // Asks libmpv for the audio outputs on a worker thread; audioDevicesChanged
    // follows. Does nothing without libmpv.
    Q_INVOKABLE void refreshAudioDevices();

signals:
    void wiringChanged();
    void audioDevicesChanged();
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
    // mpv integrated: Main.qml shows the PlayerView for this file.
    void embeddedPlayRequested(const QString &fileId, const QString &filePath, const QString &title,
                               double startMs);

private:
    static constexpr int kWatchPollMs = 250;
    static constexpr int kSettleMs = 500;       // let the player go full screen first
    static constexpr int kWatchTimeoutMs = 10000;
    static constexpr int kHandOverSeconds = 5;  // mpv: shorter runs = handed over

    PlayerSettings settings() const;
    static int monitorIndex(const QString &screenName);
    bool checkPlayable(const QString &fileId, QString *file);
    bool playEmbedded(const QString &fileId, const QString &file, qint64 startMs);
    bool startProcess(const QString &exe, const QStringList &args);
    void onFinished();

    // Resume for the external mpv (playerresume.cpp): one IPC watcher per
    // started mpv, so a second movie never mixes up the positions.
    MpvIpcWatcher *startResumeWatch(const QString &fileId, const QString &ipcServer);
    void storeResume(const QString &fileId, qint64 positionMs, qint64 durationMs);

    // Minimize watch: MPC-HC by window enumeration, mpv by its IPC channel.
    void startMinimizeWatch(const QString &exeFileName, MpvIpcWatcher *ipc);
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
    QPointer<MpvIpcWatcher> m_ipc;      // the running mpv's watcher (owned by itself)
    bool m_watching = false;

    QString m_playerExe;                // MPC-HC file name of the running player
    QTimer m_exitPoll;                  // waits for a taken-over player window to close

    QVariantList m_audioDevices;
    bool m_audioDevicesPending = false;
};
