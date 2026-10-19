#pragma once

// Internals shared by backuparchive.cpp and backuprestore.cpp.

#include <QDir>
#include <QFile>
#include <QString>
#include <QStringList>

#include <miniz.h>

namespace BackupDetail {

QString tr(const char *text);
bool fail(QString *error, const QString &message);

// Data-folder entries (files or folders) that make up a category.
QStringList entriesFor(const QString &category);
// Category of an archive entry name ("" = not part of any category).
QString categoryOf(const QString &archiveName);
bool isSafeName(const QString &name);

size_t writeToDevice(void *opaque, mz_uint64 offset, const void *buffer, size_t size);
size_t readFromDevice(void *opaque, mz_uint64 offset, void *buffer, size_t size);

// A ZIP opened for reading through QFile; closed on destruction.
struct ZipReader
{
    QFile file;
    mz_zip_archive zip{};

    ~ZipReader();
    bool open(const QString &path, QString *error);

private:
    bool m_open = false;
};

} // namespace BackupDetail
