// Reading side of backups: inspect, extract into the staging folder, and the
// pending restore that is applied at the next start.

#include "backuparchive.h"

#include "appinfo.h"
#include "backuparchive_p.h"
#include "jsonfile.h"

#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSet>

using namespace BackupDetail;

namespace {

const QString kMarker = QStringLiteral("restore.json");

struct Entry
{
    mz_uint index = 0;
    QString name;
    qint64 size = 0;
};

bool readManifest(mz_zip_archive &zip, BackupInfo &info, QStringList &listed)
{
    const int index = mz_zip_reader_locate_file(&zip, "manifest.json", nullptr, 0);
    size_t size = 0;
    void *data = index < 0 ? nullptr : mz_zip_reader_extract_to_heap(&zip, mz_uint(index), &size, 0);
    const QByteArray json = data ? QByteArray(static_cast<const char *>(data), qsizetype(size)) : QByteArray();
    mz_free(data);
    const QJsonObject o = QJsonDocument::fromJson(json).object();
    if (o.value("app").toString() != AppInfo::name())
        return fail(&info.error, tr("This file is not a MatryoshkaV2 backup."));
    info.appVersion = o.value("version").toString();
    info.createdAt = QDateTime::fromString(o.value("created").toString(), Qt::ISODateWithMs).toLocalTime();
    for (const QJsonValue &v : o.value("categories").toArray())
        listed << v.toString();
    return true;
}

// Data entries of the archive that belong to one of `categories`.
QList<Entry> dataEntries(mz_zip_archive &zip, const QStringList &categories)
{
    QList<Entry> entries;
    const mz_uint count = mz_zip_reader_get_num_files(&zip);
    for (mz_uint i = 0; i < count; ++i) {
        mz_zip_archive_file_stat st;
        if (!mz_zip_reader_file_stat(&zip, i, &st) || st.m_is_directory)
            continue;
        const QString name = QString::fromUtf8(st.m_filename);
        if (isSafeName(name) && categories.contains(categoryOf(name)))
            entries.append({i, name, qint64(st.m_uncomp_size)});
    }
    return entries;
}

bool extractEntries(mz_zip_archive &zip, const QList<Entry> &entries, const QDir &staging,
                    const BackupArchive::Progress &progress, QString *error)
{
    qint64 total = 0;
    for (const Entry &e : entries)
        total += e.size;
    qint64 done = 0;
    for (const Entry &e : entries) {
        const QString target = staging.filePath(e.name);
        QDir().mkpath(QFileInfo(target).absolutePath());
        QFile out(target);
        if (!out.open(QIODevice::WriteOnly))
            return fail(error, tr("Could not write %1: %2").arg(QDir::toNativeSeparators(target), out.errorString()));
        if (!mz_zip_reader_extract_to_callback(&zip, e.index, writeToDevice, &out, 0))
            return fail(error, tr("The backup is damaged (%1).").arg(e.name));
        done += e.size;
        if (progress && !progress(done, total))
            return fail(error, tr("The restore was cancelled."));
    }
    return true;
}

bool writeMarker(const QDir &staging, const QStringList &categories, QString *error)
{
    // Covers replace both folders even when the backup had none, so the
    // result always matches the backup.
    if (categories.contains(BackupCategory::Covers))
        for (const QString &dir : entriesFor(BackupCategory::Covers))
            staging.mkpath(dir);
    const QJsonObject marker{{"categories", QJsonArray::fromStringList(categories)}};
    return JsonFile::writeObject(staging.filePath(kMarker), marker, false, error);
}

// Replaces `target` (file or folder) with `staged`; a missing `staged` is skipped.
bool replaceEntry(const QString &staged, const QString &target)
{
    const QFileInfo source(staged);
    if (!source.exists())
        return true;
    if (source.isFile()) {
        QFile::remove(target);
        return QFile::rename(staged, target);
    }
    const QString old = target + QStringLiteral(".old");
    QDir(old).removeRecursively();
    if (QFileInfo::exists(target) && !QDir().rename(target, old))
        return false;
    const bool ok = QDir().rename(staged, target);
    QDir(old).removeRecursively();
    return ok;
}

} // namespace

namespace BackupArchive {

BackupInfo inspect(const QString &zipPath)
{
    BackupInfo info;
    ZipReader reader;
    QStringList listed;
    if (!reader.open(zipPath, &info.error) || !readManifest(reader.zip, info, listed))
        return info;
    QSet<QString> present;
    for (const Entry &e : dataEntries(reader.zip, BackupCategory::all())) {
        const QString category = categoryOf(e.name);
        present.insert(category);
        if (category == BackupCategory::Covers)
            ++info.coverFileCount;
    }
    for (const QString &category : BackupCategory::all())
        if (present.contains(category) || (category == BackupCategory::Covers && listed.contains(category)))
            info.categories << category;
    info.valid = true;
    return info;
}

bool extract(const QString &zipPath, const QStringList &categories, const QString &stagingDir,
             const Progress &progress, QString *error)
{
    QDir staging(stagingDir);
    staging.removeRecursively();
    if (!QDir().mkpath(stagingDir))
        return fail(error, tr("Could not create %1.").arg(QDir::toNativeSeparators(stagingDir)));
    ZipReader reader;
    bool ok = reader.open(zipPath, error)
              && extractEntries(reader.zip, dataEntries(reader.zip, categories), staging, progress, error)
              && writeMarker(staging, categories, error);
    if (!ok)
        staging.removeRecursively();
    return ok;
}

} // namespace BackupArchive

namespace PendingRestore {

QString stagingDir(const QString &dataDir)
{
    return dataDir + QStringLiteral("/restore-pending");
}

bool isPending(const QString &dataDir)
{
    return QFileInfo::exists(stagingDir(dataDir) + QLatin1Char('/') + kMarker);
}

bool apply(const QString &dataDir, QString *error)
{
    const QDir staging(stagingDir(dataDir));
    const QJsonObject marker = JsonFile::readObject(staging.filePath(kMarker));
    QStringList failed;
    for (const QJsonValue &category : marker.value("categories").toArray())
        for (const QString &entry : entriesFor(category.toString()))
            if (!replaceEntry(staging.filePath(entry), QDir(dataDir).filePath(entry)))
                failed << entry;
    discard(dataDir);
    if (!failed.isEmpty())
        return fail(error, tr("Could not restore: %1").arg(failed.join(QStringLiteral(", "))));
    return true;
}

void discard(const QString &dataDir)
{
    QDir(stagingDir(dataDir)).removeRecursively();
}

} // namespace PendingRestore
