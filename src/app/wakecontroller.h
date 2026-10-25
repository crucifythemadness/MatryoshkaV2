#pragma once

#include "foldersmodel.h"

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// Wakes the machine behind a network share (Wake-on-LAN) and waits until the
// share is reachable again, at most `timeoutSeconds`. The usual drive check can
// hang for half a minute on a sleeping share, so a short TCP connect to the
// file-sharing port (SMB 445, NFS 2049) tells when it is worth checking again.
class WakeController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(FoldersModel *folders READ folders WRITE setFolders NOTIFY foldersChanged)
    // "idle" | "waiting" | "awake" | "timeout" | "error"
    Q_PROPERTY(QString state READ state NOTIFY changed)
    Q_PROPERTY(QString volumeId READ volumeId NOTIFY changed)
    Q_PROPERTY(QString hostName READ hostName NOTIFY changed)
    Q_PROPERTY(QString shareName READ shareName NOTIFY changed)
    Q_PROPERTY(QString sharePath READ sharePath NOTIFY changed)
    Q_PROPERTY(QString ipAddress READ ipAddress NOTIFY changed)
    Q_PROPERTY(QString macAddress READ macAddress NOTIFY changed)
    Q_PROPERTY(bool macLearned READ macLearned NOTIFY changed)
    Q_PROPERTY(QString errorText READ errorText NOTIFY changed)
    Q_PROPERTY(int elapsed READ elapsed NOTIFY changed)
    Q_PROPERTY(int timeoutSeconds READ timeoutSeconds CONSTANT)

public:
    explicit WakeController(QObject *parent = nullptr);

    FoldersModel *folders() const { return m_folders; }
    void setFolders(FoldersModel *folders);
    QString state() const { return m_state; }
    QString volumeId() const { return m_volumeId; }
    QString hostName() const { return m_host; }
    QString shareName() const { return m_shareName; }
    QString sharePath() const { return m_sharePath; }
    QString ipAddress() const { return m_ip; }
    QString macAddress() const { return m_mac; }
    bool macLearned() const { return m_macLearned; }
    QString errorText() const { return m_error; }
    int elapsed() const { return m_elapsed; }
    int timeoutSeconds() const { return m_timeout; }

    Q_INVOKABLE void prepare(const QString &volumeId);   // fills the info, state "idle"
    Q_INVOKABLE QString wake(const QString &macText);    // "" or an error text
    Q_INVOKABLE void cancel();

signals:
    void foldersChanged();
    void changed();
    void finished(bool success, const QString &hostName);

private:
    void tick();
    void probeHost();
    void checkOnline();
    void stop(const QString &state);

    QPointer<FoldersModel> m_folders;
    QString m_state = QStringLiteral("idle");
    QString m_volumeId, m_host, m_shareName, m_sharePath, m_ip, m_mac, m_error;
    QByteArray m_macBytes;
    bool m_macLearned = false;
    int m_elapsed = 0;
    int m_timeout = 60;
    QTimer m_ticker;   // 1 s: elapsed, re-send, deadline
    QTimer m_probe;    // 3 s: is the share's port answering yet?
};
