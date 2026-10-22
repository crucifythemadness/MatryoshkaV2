#pragma once

#include "mediafile.h"

#include <QList>
#include <QString>

// Persistence of the library. JSON today (JsonLibraryStore); the interface
// keeps a later switch (e.g. SQLite) local to one class.
class ILibraryStore
{
public:
    virtual ~ILibraryStore() = default;
    virtual QList<MediaFile> load() = 0;
    virtual bool save(const QList<MediaFile> &files) = 0;
};

class JsonLibraryStore : public ILibraryStore
{
public:
    explicit JsonLibraryStore(const QString &filePath);

    QList<MediaFile> load() override;
    bool save(const QList<MediaFile> &files) override;   // atomic, compact JSON

    QString filePath() const { return m_filePath; }
    // True if the last load() upgraded an older format; the caller saves once.
    bool migratedOnLastLoad() const { return m_migrated; }

    static void migrateFromV1(MediaFile &file);

private:
    QString m_filePath;
    bool m_migrated = false;
};
