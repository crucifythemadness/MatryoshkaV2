#include "backuprestorecontroller.h"

#include "appinfo.h"
#include "paths.h"

#include <QCoreApplication>
#include <QDate>
#include <QDesktopServices>
#include <QDir>
#include <QProcess>
#include <QtConcurrent>

#include <memory>

namespace {

QString zipPathOf(const QUrl &url)
{
    QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    if (!path.endsWith(QLatin1String(".zip"), Qt::CaseInsensitive))
        path += QStringLiteral(".zip");
    return path;
}

QVariantMap toMap(const BackupInfo &info)
{
    return {{"valid", info.valid},
            {"error", info.error},
            {"version", info.appVersion},
            {"created", info.createdAt},
            {"categories", info.categories},
            {"coverFiles", info.coverFileCount}};
}

} // namespace

BackupRestoreController::BackupRestoreController(QObject *parent)
    : QObject(parent)
{
}

BackupRestoreController::~BackupRestoreController()
{
    m_cancel = true;
    m_future.waitForFinished();
}

QString BackupRestoreController::dataDir() const
{
    return QDir::toNativeSeparators(Paths::dataDir());
}

void BackupRestoreController::refreshSizes()
{
    // Walking thousands of cover files is quick on a local disk, but still I/O.
    const QString dir = Paths::dataDir();
    QPointer<BackupRestoreController> self(this);
    (void)QtConcurrent::run([self, dir]() {
        QVariantMap sizes;
        const QMap<QString, qint64> raw = BackupArchive::categorySizes(dir);
        for (auto it = raw.cbegin(); it != raw.cend(); ++it)
            sizes.insert(it.key(), it.value());
        QMetaObject::invokeMethod(qApp, [self, sizes]() {
            if (self) {
                self->m_sizes = sizes;
                emit self->sizesChanged();
            }
        }, Qt::QueuedConnection);
    });
}

QString BackupRestoreController::suggestedFileName() const
{
    return QStringLiteral("%1-Backup-%2.zip").arg(AppInfo::name(), QDate::currentDate().toString(Qt::ISODate));
}

QString BackupRestoreController::displayPath(const QUrl &url) const
{
    return QDir::toNativeSeparators(url.isLocalFile() ? url.toLocalFile() : url.toString());
}

void BackupRestoreController::backup(const QStringList &categories, const QUrl &file)
{
    const QString dir = Paths::dataDir();
    const QString zip = zipPathOf(file);
    auto progress = progressReporter();
    runJob([=]() {
        Outcome o;
        int files = 0;
        o.ok = BackupArchive::create(dir, categories, zip, progress, &o.message, &files);
        if (o.ok)
            o.message = tr("Backup saved: %1 (%n file(s))", nullptr, files).arg(QDir::toNativeSeparators(zip));
        return o;
    }, [this](const Outcome &o) { emit backupFinished(o.ok, o.message); });
}

void BackupRestoreController::inspect(const QUrl &file)
{
    const QString zip = file.isLocalFile() ? file.toLocalFile() : file.toString();
    runJob([zip]() {
        Outcome o;
        o.info = toMap(BackupArchive::inspect(zip));
        return o;
    }, [this](const Outcome &o) { emit inspected(o.info); });
}

void BackupRestoreController::restore(const QUrl &file, const QStringList &categories)
{
    const QString zip = file.isLocalFile() ? file.toLocalFile() : file.toString();
    const QString staging = PendingRestore::stagingDir(Paths::dataDir());
    auto progress = progressReporter();
    runJob([=]() {
        Outcome o;
        o.ok = BackupArchive::extract(zip, categories, staging, progress, &o.message);
        return o;
    }, [this](const Outcome &o) { emit restoreStaged(o.ok, o.message); });
}

void BackupRestoreController::cancel()
{
    m_cancel = true;
}

void BackupRestoreController::restartToFinishRestore()
{
    // The new instance waits for this one's instance lock, then applies the
    // staged files before it loads anything (main.cpp).
    QProcess::startDetached(QCoreApplication::applicationFilePath(), {kFinishRestoreArg});
    QCoreApplication::quit();
}

void BackupRestoreController::restart()
{
    // The same start as after a restore: the new instance waits for this one
    // to release the data folder and must not hand over to it. With nothing
    // staged, no restore is applied.
    restartToFinishRestore();
}

void BackupRestoreController::openDataFolder() const
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(Paths::dataDir()));
}

void BackupRestoreController::runJob(std::function<Outcome()> work, std::function<void(const Outcome &)> done)
{
    if (m_busy)
        return;
    m_cancel = false;
    setProgress(0.0);
    setBusy(true);
    m_future = QtConcurrent::run([this, work = std::move(work), done = std::move(done)]() {
        const Outcome outcome = work();
        // The destructor waits for this job, so `this` is alive when posting.
        QMetaObject::invokeMethod(this, [this, done, outcome]() {
            setBusy(false);
            done(outcome);
        }, Qt::QueuedConnection);
    });
}

BackupArchive::Progress BackupRestoreController::progressReporter()
{
    auto last = std::make_shared<int>(-1);
    return [this, last](qint64 done, qint64 total) {
        const int permille = total > 0 ? int(done * 1000 / total) : 1000;
        if (permille != *last) {   // at most 1000 updates, however many files
            *last = permille;
            QMetaObject::invokeMethod(this, [this, permille]() { setProgress(permille / 1000.0); },
                                      Qt::QueuedConnection);
        }
        return !m_cancel.load();
    };
}

void BackupRestoreController::setBusy(bool busy)
{
    if (busy != m_busy) {
        m_busy = busy;
        emit busyChanged();
    }
}

void BackupRestoreController::setProgress(double progress)
{
    if (!qFuzzyCompare(progress + 1.0, m_progress + 1.0)) {
        m_progress = progress;
        emit progressChanged();
    }
}
