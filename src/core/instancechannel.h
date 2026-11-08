#pragma once

#include <QObject>
#include <QStringList>

class QLocalServer;
class QLocalSocket;

// Keeps MatryoshkaV2 to one instance per data folder. Two instances would write
// the same library.json and config.json, and a remote control (FLIRC hotkey)
// pressed twice would open a second window.
//
// The instance that holds the instance lock (main.cpp) listens on a local
// socket (Windows named pipe, Unix socket elsewhere), restricted to the current
// user. A second start sends its command line there and exits; the first emits
// activationRequested and comes to the front. Only known flags are acted on.
class InstanceChannel : public QObject
{
    Q_OBJECT
    // Started with --mediacenter (the Start menu entry "MatryoshkaV2 Media Center").
    Q_PROPERTY(bool startInMediaCenter READ startInMediaCenter CONSTANT)

public:
    static constexpr char kMediaCenterArg[] = "--mediacenter";

    InstanceChannel(const QString &dataDir, const QStringList &arguments, QObject *parent = nullptr);

    // First instance: accept messages from later starts.
    bool listen();
    // Later start: hands this process's arguments to the running instance.
    // False if no instance answered within the timeout.
    bool forwardToRunning(int timeoutMs = 3000) const;

    bool startInMediaCenter() const { return wantsMediaCenter(m_arguments); }

    // Derived from the data folder, so test instances with MATRYOSHKA_DATA_DIR
    // (and other users) never meet.
    static QString serverName(const QString &dataDir);
    static bool wantsMediaCenter(const QStringList &arguments);

signals:
    void activationRequested(bool mediaCenter);

private:
    void acceptConnection();

    QString m_name;
    QStringList m_arguments;
    QLocalServer *m_server = nullptr;
};
