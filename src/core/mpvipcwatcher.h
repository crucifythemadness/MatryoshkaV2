#pragma once

#include <QByteArray>
#include <QLocalSocket>
#include <QObject>
#include <QTimer>

// Talks to mpv's JSON IPC channel (--input-ipc-server). It reports when mpv's
// video window exists ("vo-configured" becomes true) and, when mpv quits,
// where playback was (for resuming later). Works on Windows (named pipe),
// Linux X11 and Wayland (Unix socket) - unlike window enumeration.
//
// Usage: pass serverPath() to mpv via PlayerProfile::arguments(), then start().
// The watcher retries connecting until mpv has created the channel and gives
// up after kConnectTimeoutMs.
class MpvIpcWatcher : public QObject
{
    Q_OBJECT
public:
    static constexpr int kConnectTimeoutMs = 60 * 1000;
    static constexpr int kPositionPollMs = 1000;

    explicit MpvIpcWatcher(const QString &serverPath, QObject *parent = nullptr);

    void start();
    QString serverPath() const { return m_path; }
    qint64 positionMs() const { return m_positionMs; }
    qint64 durationMs() const { return m_durationMs; }

    // A fresh, unique channel path for one player start:
    // Windows "\\.\pipe\matryoshka-mpv-<pid>-<n>", Linux "<runtime dir>/matryoshka-mpv-<pid>-<n>.sock".
    static QString uniqueServerPath();

signals:
    void windowReady();
    // mpv closed the channel (it quit). The last position seen, at most
    // kPositionPollMs old; -1 if none was seen. `durationMs` 0 = unknown.
    void stopped(qint64 positionMs, qint64 durationMs);

private:
    void tryConnect();
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void handleMessage(const QByteArray &line);

    QString m_path;
    QLocalSocket m_socket;
    QTimer m_retry;
    QTimer m_poll;
    qint64 m_connectStartMs = 0;
    QByteArray m_buffer;
    qint64 m_positionMs = -1;
    qint64 m_durationMs = 0;
    bool m_reported = false;
    bool m_connected = false;
};
