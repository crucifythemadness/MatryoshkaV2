#pragma once

#include <QByteArray>
#include <QLocalSocket>
#include <QObject>
#include <QTimer>

// Talks to mpv's JSON IPC channel (--input-ipc-server) and reports when mpv's
// video window exists ("vo-configured" becomes true). Works on Windows (named
// pipe), Linux X11 and Wayland (Unix socket) - unlike window enumeration.
//
// Usage: pass serverPath() to mpv via PlayerProfile::arguments(), then start().
// The watcher retries connecting until mpv has created the channel; the
// caller owns the overall timeout.
class MpvIpcWatcher : public QObject
{
    Q_OBJECT
public:
    explicit MpvIpcWatcher(const QString &serverPath, QObject *parent = nullptr);

    void start();
    QString serverPath() const { return m_path; }

    // A fresh, unique channel path for one player start:
    // Windows "\\.\pipe\matryoshka-mpv-<pid>-<n>", Linux "<runtime dir>/matryoshka-mpv-<pid>-<n>.sock".
    static QString uniqueServerPath();

signals:
    void windowReady();

private:
    void tryConnect();
    void onConnected();
    void onReadyRead();
    void handleMessage(const QByteArray &line);

    QString m_path;
    QLocalSocket m_socket;
    QTimer m_retry;
    QByteArray m_buffer;
    bool m_reported = false;
};
