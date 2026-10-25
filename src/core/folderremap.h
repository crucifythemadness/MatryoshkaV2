#pragma once

#include "mediafile.h"

#include <QList>
#include <QString>

// Moving a scan folder's library entries to a new location (volume ID +
// relative path), e.g. a local disk on one machine that is a network share on
// another. Entries keep their id and history; nothing is scanned again.
namespace FolderRemap {

// "Filme/Dune (2021)/Dune.mkv" with oldRel "Filme", newRel "Video/Filme" ->
// "Video/Filme/Dune (2021)/Dune.mkv". The part below the folder is taken from
// `path`, so a case difference in oldRel (Windows) does not matter.
QString mapPath(const QString &oldRel, const QString &newRel, const QString &path);

struct Result
{
    int remapped = 0;
    int mergedDuplicates = 0;   // entries already at the target, dropped in favour of the re-mapped ones
};

// Rewrites every file inside (oldVolume, oldRel). A file already known at the
// target path (the new location was added and scanned before) is a duplicate:
// it is removed, and its newer play state goes to the re-mapped entry.
Result remapFiles(QList<MediaFile> &files, const QString &oldVolume, const QString &oldRel,
                  const QString &newVolume, const QString &newRel);

// Up to `count` files inside the folder, spread over it - to check that they
// exist at the new location before re-mapping.
QList<MediaFile> sampleFiles(const QList<MediaFile> &files, const QString &volumeId,
                             const QString &relativePath, int count = 5);

} // namespace FolderRemap
