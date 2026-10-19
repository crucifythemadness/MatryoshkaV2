#include "backuparchive.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

class TestBackupArchive : public QObject
{
    Q_OBJECT
private slots:
    void roundTripAllCategories();
    void restoreOnlyChosenCategories();
    void coversRestoreReplacesFolders();
    void cancelLeavesNoFile();
    void emptyDataFolderFails();
    void foreignFileIsRejected();

private:
    static void put(const QString &path, const QByteArray &data);
    static QByteArray get(const QString &path);
    static void seed(const QString &dataDir, const QByteArray &tag);
};

void TestBackupArchive::put(const QString &path, const QByteArray &data)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(data);
}

QByteArray TestBackupArchive::get(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

void TestBackupArchive::seed(const QString &dataDir, const QByteArray &tag)
{
    put(dataDir + "/config.json", "{\"c\":\"" + tag + "\"}");
    put(dataDir + "/volumes.json", "{\"v\":\"" + tag + "\"}");
    put(dataDir + "/library.json", "{\"l\":\"" + tag + "\"}");
    put(dataDir + "/covers/603.jpg", QByteArray(5000, 'J') + tag);
    put(dataDir + "/covers/backdrops/603.jpg", "B" + tag);
    put(dataDir + "/tmdb/603.json", "{\"t\":\"" + tag + "\"}");
}

void TestBackupArchive::roundTripAllCategories()
{
    QTemporaryDir source, target, out;
    seed(source.path(), "old-machine");
    const QString zip = out.filePath("backup.zip");
    QString error;
    int files = 0;
    QVERIFY2(BackupArchive::create(source.path(), BackupCategory::all(), zip, {}, &error, &files), qPrintable(error));
    QCOMPARE(files, 6);

    const BackupInfo info = BackupArchive::inspect(zip);
    QVERIFY2(info.valid, qPrintable(info.error));
    QCOMPARE(info.categories, BackupCategory::all());
    QCOMPARE(info.coverFileCount, 3);
    QVERIFY(info.createdAt.isValid());

    seed(target.path(), "new-machine");
    QVERIFY2(BackupArchive::extract(zip, BackupCategory::all(), PendingRestore::stagingDir(target.path()), {}, &error),
             qPrintable(error));
    QVERIFY(PendingRestore::isPending(target.path()));
    QVERIFY2(PendingRestore::apply(target.path(), &error), qPrintable(error));
    QVERIFY(!PendingRestore::isPending(target.path()));
    QVERIFY(!QFileInfo::exists(PendingRestore::stagingDir(target.path())));
    for (const char *name : {"config.json", "volumes.json", "library.json", "covers/603.jpg",
                             "covers/backdrops/603.jpg", "tmdb/603.json"})
        QCOMPARE(get(target.filePath(name)), get(source.filePath(name)));
}

void TestBackupArchive::restoreOnlyChosenCategories()
{
    QTemporaryDir source, target, out;
    seed(source.path(), "backup");
    seed(target.path(), "current");
    const QString zip = out.filePath("b.zip");
    QVERIFY(BackupArchive::create(source.path(), BackupCategory::all(), zip, {}, nullptr));
    QVERIFY(BackupArchive::extract(zip, {BackupCategory::Library}, PendingRestore::stagingDir(target.path()), {}, nullptr));
    QVERIFY(PendingRestore::apply(target.path()));
    QCOMPARE(get(target.filePath("library.json")), QByteArray("{\"l\":\"backup\"}"));
    QCOMPARE(get(target.filePath("config.json")), QByteArray("{\"c\":\"current\"}"));
    QCOMPARE(get(target.filePath("tmdb/603.json")), QByteArray("{\"t\":\"current\"}"));
}

void TestBackupArchive::coversRestoreReplacesFolders()
{
    QTemporaryDir source, target, out;
    seed(source.path(), "backup");
    seed(target.path(), "current");
    put(target.filePath("covers/999.jpg"), "only here");
    const QString zip = out.filePath("b.zip");
    QVERIFY(BackupArchive::create(source.path(), {BackupCategory::Covers}, zip, {}, nullptr));
    QCOMPARE(BackupArchive::inspect(zip).categories, QStringList{BackupCategory::Covers});
    QVERIFY(BackupArchive::extract(zip, {BackupCategory::Covers}, PendingRestore::stagingDir(target.path()), {}, nullptr));
    QVERIFY(PendingRestore::apply(target.path()));
    QVERIFY(!QFileInfo::exists(target.filePath("covers/999.jpg")));   // replaced, not merged
    QVERIFY(!QFileInfo::exists(target.filePath("covers.old")));
    QCOMPARE(get(target.filePath("covers/backdrops/603.jpg")), QByteArray("Bbackup"));
}

void TestBackupArchive::cancelLeavesNoFile()
{
    QTemporaryDir source, out;
    seed(source.path(), "x");
    const QString zip = out.filePath("cancelled.zip");
    QString error;
    const auto cancelAtOnce = [](qint64, qint64) { return false; };
    QVERIFY(!BackupArchive::create(source.path(), BackupCategory::all(), zip, cancelAtOnce, &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!QFileInfo::exists(zip));
}

void TestBackupArchive::emptyDataFolderFails()
{
    QTemporaryDir empty, out;
    QString error;
    QVERIFY(!BackupArchive::create(empty.path(), BackupCategory::all(), out.filePath("e.zip"), {}, &error));
    QVERIFY(!error.isEmpty());
}

void TestBackupArchive::foreignFileIsRejected()
{
    QTemporaryDir dir;
    put(dir.filePath("not-a-zip.zip"), "hello");
    QVERIFY(!BackupArchive::inspect(dir.filePath("not-a-zip.zip")).valid);
    QVERIFY(!BackupArchive::inspect(dir.filePath("missing.zip")).valid);
    QVERIFY(!BackupArchive::extract(dir.filePath("not-a-zip.zip"), BackupCategory::all(),
                                    PendingRestore::stagingDir(dir.path()), {}, nullptr));
    QVERIFY(!PendingRestore::isPending(dir.path()));
}

QTEST_GUILESS_MAIN(TestBackupArchive)
#include "tst_backuparchive.moc"
