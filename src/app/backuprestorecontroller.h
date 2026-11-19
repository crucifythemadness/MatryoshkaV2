#pragma once

#include "backuparchive.h"

#include <QFuture>
#include <QObject>
#include <QUrl>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <atomic>
#include <functional>

// Backup and restore for BackupDialog.qml / RestoreDialog.qml. The archive
// work (BackupArchive) runs on the thread pool: a backup can hold thousands of
// covers and the ZIP may live on a network share.
//
// Restore only unpacks into a staging folder; restartToFinishRestore() then
// starts a new instance, which puts the files in place before loading
// anything (see main.cpp) - the running app could otherwise overwrite them.
class BackupRestoreController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)  // 0..1
    Q_PROPERTY(QVariantMap sizes READ sizes NOTIFY sizesChanged)      // category -> bytes
    Q_PROPERTY(QString dataDir READ dataDir CONSTANT)

public:
    static inline const QString kFinishRestoreArg = QStringLiteral("--finish-restore");

    explicit BackupRestoreController(QObject *parent = nullptr);
    ~BackupRestoreController() override;

    bool busy() const { return m_busy; }
    double progress() const { return m_progress; }
    QVariantMap sizes() const { return m_sizes; }
    QString dataDir() const;

    Q_INVOKABLE void refreshSizes();
    Q_INVOKABLE QString suggestedFileName() const;   // MatryoshkaV2-Backup-<date>.zip
    Q_INVOKABLE QString displayPath(const QUrl &url) const;
    Q_INVOKABLE void backup(const QStringList &categories, const QUrl &file);   // -> backupFinished
    Q_INVOKABLE void inspect(const QUrl &file);                                 // -> inspected
    Q_INVOKABLE void restore(const QUrl &file, const QStringList &categories);  // -> restoreStaged
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void restartToFinishRestore();
    // Plain restart (e.g. the integrated player needs the OpenGL scene graph).
    Q_INVOKABLE void restart();
    Q_INVOKABLE void openDataFolder() const;

signals:
    void busyChanged();
    void progressChanged();
    void sizesChanged();
    void backupFinished(bool ok, const QString &message);
    void inspected(const QVariantMap &info);
    void restoreStaged(bool ok, const QString &message);

private:
    struct Outcome
    {
        bool ok = false;
        QString message;
        QVariantMap info;   // inspect() only
    };

    void runJob(std::function<Outcome()> work, std::function<void(const Outcome &)> done);
    BackupArchive::Progress progressReporter();
    void setBusy(bool busy);
    void setProgress(double progress);

    QFuture<void> m_future;
    std::atomic_bool m_cancel{false};
    bool m_busy = false;
    double m_progress = 0.0;
    QVariantMap m_sizes;
};
