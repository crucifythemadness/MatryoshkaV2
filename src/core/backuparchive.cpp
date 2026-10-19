#include "backuparchive.h"

#include "appinfo.h"
#include "backuparchive_p.h"
#include "jsonfile.h"

#include <QCoreApplication>
#include <QDirIterator>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>

namespace BackupCategory {
QStringList all()
{
    return {Settings, Folders, Library, Covers};
}
} // namespace BackupCategory

namespace BackupDetail {

QString tr(const char *text)
{
    return QCoreApplication::translate("BackupArchive", text);
}

bool fail(QString *error, const QString &message)
{
    if (error)
        *error = message;
    return false;
}

QStringList entriesFor(const QString &category)
{
    if (category == BackupCategory::Settings) return {QStringLiteral("config.json")};
    if (category == BackupCategory::Folders) return {QStringLiteral("volumes.json")};
    if (category == BackupCategory::Library) return {QStringLiteral("library.json")};
    if (category == BackupCategory::Covers) return {QStringLiteral("covers"), QStringLiteral("tmdb")};
    return {};
}

QString categoryOf(const QString &archiveName)
{
    const QString top = archiveName.section(QLatin1Char('/'), 0, 0);
    for (const QString &category : BackupCategory::all())
        if (entriesFor(category).contains(top))
            return category;
    return {};
}

// Rejects anything that could escape the staging folder ("zip slip").
bool isSafeName(const QString &name)
{
    return !name.isEmpty() && !name.startsWith(QLatin1Char('/')) && !name.contains(QLatin1Char('\\'))
           && !name.contains(QLatin1Char(':')) && !name.split(QLatin1Char('/')).contains(QStringLiteral(".."));
}

size_t writeToDevice(void *opaque, mz_uint64 offset, const void *buffer, size_t size)
{
    auto *device = static_cast<QFileDevice *>(opaque);
    if (device->pos() != qint64(offset) && !device->seek(qint64(offset)))
        return 0;
    return device->write(static_cast<const char *>(buffer), qint64(size)) == qint64(size) ? size : 0;
}

size_t readFromDevice(void *opaque, mz_uint64 offset, void *buffer, size_t size)
{
    auto *device = static_cast<QFileDevice *>(opaque);
    if (device->pos() != qint64(offset) && !device->seek(qint64(offset)))
        return 0;
    const qint64 n = device->read(static_cast<char *>(buffer), qint64(size));
    return n < 0 ? 0 : size_t(n);
}

ZipReader::~ZipReader()
{
    if (m_open)
        mz_zip_reader_end(&zip);
}

bool ZipReader::open(const QString &path, QString *error)
{
    file.setFileName(path);
    if (!file.open(QIODevice::ReadOnly))
        return fail(error, tr("Could not open %1: %2").arg(QDir::toNativeSeparators(path), file.errorString()));
    zip.m_pRead = readFromDevice;
    zip.m_pIO_opaque = &file;
    m_open = mz_zip_reader_init(&zip, mz_uint64(file.size()), 0);
    return m_open || fail(error, tr("This file is not a MatryoshkaV2 backup (no valid ZIP archive)."));
}

} // namespace BackupDetail

using namespace BackupDetail;

namespace {

struct DataFile
{
    QString name;   // relative to the data folder, '/' separators
    qint64 size = 0;
};

QList<DataFile> collectFiles(const QString &dataDir, const QStringList &categories)
{
    const QDir root(dataDir);
    QList<DataFile> files;
    for (const QString &category : categories) {
        for (const QString &entry : entriesFor(category)) {
            const QFileInfo info(root.filePath(entry));
            if (info.isFile()) {
                files.append({entry, info.size()});
                continue;
            }
            QDirIterator it(info.filePath(), QDir::Files, QDirIterator::Subdirectories);
            while (it.hasNext()) {
                const QFileInfo file = it.nextFileInfo();
                files.append({root.relativeFilePath(file.filePath()), file.size()});
            }
        }
    }
    return files;
}

QByteArray manifest(const QStringList &categories)
{
    const QJsonObject o{{"app", AppInfo::name()},
                        {"format", 1},
                        {"version", AppInfo::version()},
                        {"created", QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)},
                        {"categories", QJsonArray::fromStringList(categories)}};
    return QJsonDocument(o).toJson();
}

// Posters and backdrops are JPEGs already; compressing them again only costs time.
mz_uint levelFor(const QString &name)
{
    return name.endsWith(QLatin1String(".json"), Qt::CaseInsensitive) ? MZ_DEFAULT_LEVEL : MZ_NO_COMPRESSION;
}

bool addFiles(mz_zip_archive &zip, const QDir &root, const QList<DataFile> &files,
              const BackupArchive::Progress &progress, QString *error)
{
    qint64 total = 0;
    for (const DataFile &f : files)
        total += f.size;
    qint64 done = 0;
    for (const DataFile &f : files) {
        QFile in(root.filePath(f.name));
        if (!in.open(QIODevice::ReadOnly))
            return fail(error, tr("Could not read %1: %2").arg(QDir::toNativeSeparators(in.fileName()), in.errorString()));
        const QByteArray data = in.readAll();
        if (!mz_zip_writer_add_mem(&zip, f.name.toUtf8().constData(), data.constData(), size_t(data.size()), levelFor(f.name)))
            return fail(error, tr("Could not write the backup: %1").arg(QString::fromLatin1(mz_zip_get_error_string(mz_zip_get_last_error(&zip)))));
        done += f.size;
        if (progress && !progress(done, total))
            return fail(error, tr("The backup was cancelled."));
    }
    return true;
}

} // namespace

namespace BackupArchive {

QMap<QString, qint64> categorySizes(const QString &dataDir)
{
    QMap<QString, qint64> sizes;
    for (const QString &category : BackupCategory::all()) {
        qint64 sum = 0;
        for (const DataFile &f : collectFiles(dataDir, {category}))
            sum += f.size;
        sizes.insert(category, sum);
    }
    return sizes;
}

bool create(const QString &dataDir, const QStringList &categories, const QString &zipPath,
            const Progress &progress, QString *error, int *fileCount)
{
    const QList<DataFile> files = collectFiles(dataDir, categories);
    if (files.isEmpty())
        return fail(error, tr("There is nothing to back up yet."));
    QSaveFile out(zipPath);
    if (!out.open(QIODevice::WriteOnly))
        return fail(error, tr("Could not create %1: %2").arg(QDir::toNativeSeparators(zipPath), out.errorString()));

    mz_zip_archive zip{};
    zip.m_pWrite = writeToDevice;
    zip.m_pIO_opaque = &out;
    if (!mz_zip_writer_init(&zip, 0))
        return fail(error, tr("Could not start the backup archive."));
    const QByteArray meta = manifest(categories);
    bool ok = mz_zip_writer_add_mem(&zip, "manifest.json", meta.constData(), size_t(meta.size()), MZ_DEFAULT_LEVEL)
              && addFiles(zip, QDir(dataDir), files, progress, error);
    if (ok && !mz_zip_writer_finalize_archive(&zip))
        ok = fail(error, tr("Could not finish the backup archive."));
    mz_zip_writer_end(&zip);
    if (!ok) {
        out.cancelWriting();
        return false;
    }
    if (!out.commit())
        return fail(error, tr("Could not save %1: %2").arg(QDir::toNativeSeparators(zipPath), out.errorString()));
    if (fileCount)
        *fileCount = int(files.size());
    return true;
}

} // namespace BackupArchive
