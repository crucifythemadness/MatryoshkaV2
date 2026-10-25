// LibraryModel: re-mapping a scan folder. The entries move to the new volume ID +
// relative path and keep their ids, play counts, watched marks and TMDB matches.
#include "librarymodel.h"

#include "folderremap.h"
#include "volumeid.h"

#include <QFileInfo>
#include <QPair>
#include <QtConcurrent>

namespace {

// Background: identify the target (may touch a network share) and look for the
// sample files there. Returns {found, checked}.
QPair<int, int> checkSample(const QList<MediaFile> &sample, const QString &oldRel, const QString &targetPath)
{
    if (sample.isEmpty())
        return {0, 0};
    const VolumeIdentity target = VolumeId::identify(targetPath);
    const QString targetRel = VolumeId::relativePath(target.mountRoot, QFileInfo(targetPath).absoluteFilePath());
    if (!target.isValid() || targetRel.isNull())
        return {0, int(sample.size())};
    int found = 0;
    for (const MediaFile &f : sample) {
        const QFileInfo fi(VolumeId::absolutePath(target.mountRoot, FolderRemap::mapPath(oldRel, targetRel, f.relativePath)));
        found += fi.isFile() && fi.size() == f.sizeBytes ? 1 : 0;
    }
    return {found, int(sample.size())};
}

} // namespace

void LibraryModel::checkRemap(const QString &volumeId, const QString &relativePath, const QUrl &target)
{
    const QList<MediaFile> sample = FolderRemap::sampleFiles(files(), volumeId, relativePath);
    const QString targetPath = target.isLocalFile() ? target.toLocalFile() : target.toString();
    QtConcurrent::run(checkSample, sample, relativePath, targetPath)
        .then(this, [this](const QPair<int, int> &result) { emit remapChecked(result.first, result.second); });
}

void LibraryModel::remapFolderEntries(const QString &oldVolumeId, const QString &oldRelativePath,
                                      const QString &newVolumeId, const QString &newRelativePath)
{
    QList<MediaFile> list = files();
    const FolderRemap::Result result =
        FolderRemap::remapFiles(list, oldVolumeId, oldRelativePath, newVolumeId, newRelativePath);
    if (result.remapped > 0 || result.mergedDuplicates > 0) {
        setFiles(list);
        // Right away, not debounced: volumes.json already points to the new
        // location, and entries left on the old one would be orphans.
        m_saveTimer.stop();
        saveNow();
    }
    emit folderRemapDone(result.remapped, result.mergedDuplicates, volumeName(newVolumeId));
}
