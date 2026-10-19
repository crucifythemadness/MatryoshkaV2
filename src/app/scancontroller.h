#pragma once

#include "appconfig.h"
#include "foldersmodel.h"
#include "librarymodel.h"
#include "libraryscanner.h"

#include <QObject>
#include <QPointer>
#include <QThread>
#include <QtQml/qqmlregistration.h>

// Runs LibraryScanner on a worker thread and applies results to the
// LibraryModel. Requests that arrive while a scan runs are merged and run
// afterwards. Auto scan (Settings > Scan, "startupAndOnline"): scan all after
// the first drive probe, and a drive's folders whenever it comes online.
class ScanController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(AppConfig *appConfig MEMBER m_config NOTIFY wiringChanged)
    Q_PROPERTY(FoldersModel *folders READ folders WRITE setFolders NOTIFY wiringChanged)
    Q_PROPERTY(LibraryModel *library MEMBER m_library NOTIFY wiringChanged)
    Q_PROPERTY(bool scanning READ scanning NOTIFY scanningChanged)
    Q_PROPERTY(int percent READ percent NOTIFY progressChanged)       // -1 = indeterminate
    Q_PROPERTY(int phase READ phase NOTIFY progressChanged)           // LibraryScanner::Phase
    Q_PROPERTY(int done READ done NOTIFY progressChanged)
    Q_PROPERTY(int total READ total NOTIFY progressChanged)
    Q_PROPERTY(QString currentFolder READ currentFolder NOTIFY progressChanged)

public:
    explicit ScanController(QObject *parent = nullptr);
    ~ScanController() override;

    FoldersModel *folders() const { return m_folders; }
    void setFolders(FoldersModel *folders);

    bool scanning() const { return m_scanning; }
    int percent() const { return m_percent; }
    int phase() const { return m_phase; }
    int done() const { return m_done; }
    int total() const { return m_total; }
    QString currentFolder() const { return m_currentFolder; }

    Q_INVOKABLE void scanAll();
    Q_INVOKABLE void scanVolume(const QString &volumeId);
    Q_INVOKABLE void scanFolder(const QString &volumeId, const QString &relativePath);
    Q_INVOKABLE void cancel();

signals:
    void wiringChanged();
    void scanningChanged();
    void progressChanged();
    // Result summary / problems for a toast.
    void message(const QString &text, bool isError);
    void requestScan(const ScanRequest &request); // to the worker thread

private:
    void enqueue(const QList<ScanRoot> &roots);
    void startNext();
    ScanRequest buildRequest(const QList<ScanRoot> &roots) const;
    void onProgress(int percent, int phase, int done, int total, const QString &folder);
    void onFinished(const ScanResult &result);
    void onProbeCompleted();
    void onVolumeCameOnline(const QString &volumeId);
    bool autoScanEnabled() const;
    QString summary(const ScanResult &result) const;

    QThread *m_thread;                     // owned, see destructor
    LibraryScanner *m_scanner;             // lives on m_thread
    QPointer<AppConfig> m_config;
    QPointer<FoldersModel> m_folders;
    QPointer<LibraryModel> m_library;
    QList<ScanRoot> m_pending;
    bool m_startupScanDone = false;
    bool m_scanning = false;
    bool m_cancelRequested = false;
    int m_percent = 0;
    int m_phase = 0;
    int m_done = 0;
    int m_total = 0;
    QString m_currentFolder;
};
