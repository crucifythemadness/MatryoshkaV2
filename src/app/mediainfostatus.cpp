#include "mediainfostatus.h"

#include "mediainforeader.h"

#include <QDir>
#include <QUrl>

bool MediaInfoStatus::available() const
{
    return MediaInfoReader::isAvailable();
}

QString MediaInfoStatus::version() const
{
    return MediaInfoReader::version();
}

QString MediaInfoStatus::loadedFrom() const
{
    return MediaInfoReader::loadedFrom();
}

bool MediaInfoStatus::load(const QString &configuredPath)
{
    const bool ok = MediaInfoReader::load(configuredPath);
    emit changed();
    return ok;
}

QString MediaInfoStatus::localPath(const QUrl &url) const
{
    return QDir::toNativeSeparators(url.isLocalFile() ? url.toLocalFile() : url.toString());
}
