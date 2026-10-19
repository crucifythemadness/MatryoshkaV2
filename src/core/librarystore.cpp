#include "librarystore.h"

#include "jsonfile.h"

#include <QJsonArray>

namespace {
constexpr int kFormatVersion = 1;
}

JsonLibraryStore::JsonLibraryStore(const QString &filePath)
    : m_filePath(filePath)
{
}

QList<MediaFile> JsonLibraryStore::load()
{
    const QJsonObject root = JsonFile::readObject(m_filePath);
    const QJsonArray files = root.value(QStringLiteral("files")).toArray();
    QList<MediaFile> result;
    result.reserve(files.size());
    for (const QJsonValue &v : files) {
        MediaFile f = MediaFile::fromJson(v.toObject());
        if (!f.id.isEmpty() && !f.volumeId.isEmpty())
            result.append(std::move(f));
    }
    return result;
}

bool JsonLibraryStore::save(const QList<MediaFile> &files)
{
    QJsonArray array;
    for (const MediaFile &f : files)
        array.append(f.toJson());
    const QJsonObject root{{QStringLiteral("version"), kFormatVersion},
                           {QStringLiteral("files"), array}};
    return JsonFile::writeObject(m_filePath, root, /*compact=*/true);
}
