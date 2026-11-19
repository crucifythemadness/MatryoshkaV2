#include "folderremap.h"

#include "volumeid.h"

#include <QHash>

namespace FolderRemap {

namespace {

// Same rule as VolumeId::samePath: Windows paths ignore case.
QString pathKey(const QString &path)
{
#ifdef Q_OS_WIN
    return path.toLower();
#else
    return path;
#endif
}

// The duplicate may have been played or matched on this machine meanwhile.
void takeNewerState(MediaFile &kept, const MediaFile &duplicate)
{
    kept.playCount = qMax(kept.playCount, duplicate.playCount);
    if (duplicate.lastPlayedAt.isValid() && (!kept.lastPlayedAt.isValid() || duplicate.lastPlayedAt > kept.lastPlayedAt)) {
        kept.lastPlayedAt = duplicate.lastPlayedAt;
        kept.resumeMs = duplicate.resumeMs;   // the position belongs to the newer playback
    }
    if (kept.tmdbId == 0 && kept.tmdbShowId == 0 && !kept.tmdbManual
        && (duplicate.tmdbId > 0 || duplicate.tmdbShowId > 0)) {
        kept.tmdbId = duplicate.tmdbId;
        kept.tmdbShowId = duplicate.tmdbShowId;
        kept.tmdbManual = duplicate.tmdbManual;
        kept.tmdbCheckedAt = duplicate.tmdbCheckedAt;
    }
}

} // namespace

QString mapPath(const QString &oldRel, const QString &newRel, const QString &path)
{
    const QString below = oldRel.isEmpty() ? path : path.mid(oldRel.size() + 1);
    if (newRel.isEmpty())
        return below;
    return below.isEmpty() ? newRel : newRel + QLatin1Char('/') + below;
}

Result remapFiles(QList<MediaFile> &files, const QString &oldVolume, const QString &oldRel,
                  const QString &newVolume, const QString &newRel)
{
    auto moving = [&](const MediaFile &f) {
        return f.volumeId == oldVolume && VolumeId::isInside(oldRel, f.relativePath);
    };
    QHash<QString, int> atTarget;   // files already known at the new location
    for (int i = 0; i < files.size(); ++i)
        if (files.at(i).volumeId == newVolume && !moving(files.at(i)))
            atTarget.insert(pathKey(files.at(i).relativePath), i);

    Result result;
    QList<bool> drop(files.size(), false);
    for (int i = 0; i < files.size(); ++i) {
        MediaFile &f = files[i];
        if (!moving(f))
            continue;
        const QString path = mapPath(oldRel, newRel, f.relativePath);
        const int duplicate = atTarget.value(pathKey(path), -1);
        if (duplicate >= 0 && !drop.at(duplicate)) {
            takeNewerState(f, files.at(duplicate));
            drop[duplicate] = true;
            ++result.mergedDuplicates;
        }
        f.volumeId = newVolume;
        f.relativePath = path;
        ++result.remapped;
    }
    for (int i = int(files.size()) - 1; i >= 0; --i)
        if (drop.at(i))
            files.removeAt(i);
    return result;
}

QList<MediaFile> sampleFiles(const QList<MediaFile> &files, const QString &volumeId,
                             const QString &relativePath, int count)
{
    QList<int> inside;
    for (int i = 0; i < files.size(); ++i)
        if (files.at(i).volumeId == volumeId && VolumeId::isInside(relativePath, files.at(i).relativePath))
            inside.append(i);
    QList<MediaFile> sample;
    const int n = int(qMin<qsizetype>(count, inside.size()));
    for (int k = 0; k < n; ++k)
        sample.append(files.at(inside.at(int(qint64(k) * inside.size() / n))));
    return sample;
}

} // namespace FolderRemap
