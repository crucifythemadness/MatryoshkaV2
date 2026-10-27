#include "duplicatedetector.h"

#include "titleparser.h"

namespace DuplicateDetector {

QString key(const MediaFile &file)
{
    // Bitrate/duration of 0 mean "unknown" and simply don't narrow the key.
    return QStringLiteral("%1|%2|%3").arg(file.sizeBytes).arg(file.overallBitRate).arg(file.durationMs);
}

int matchMoved(QList<MediaFile> &vanished, QList<MediaFile> &found)
{
    QMultiHash<QString, int> vanishedByKey;
    for (int i = 0; i < vanished.size(); ++i)
        vanishedByKey.insert(key(vanished.at(i)), i);

    QList<bool> consumed(vanished.size(), false);
    int moves = 0;
    for (MediaFile &f : found) {
        const auto range = vanishedByKey.equal_range(key(f));
        for (auto it = range.first; it != range.second; ++it) {
            if (consumed[it.value()])
                continue;
            const MediaFile &old = vanished.at(it.value());
            f.copyUserStateFrom(old);
            if (old.mediaTypeManual)
                TitleParser::applyTo(f);   // the forced kind needs its title fields
            f.dropStaleTmdbMatch(old);
            consumed[it.value()] = true;
            ++moves;
            break;
        }
    }
    for (int i = vanished.size() - 1; i >= 0; --i)
        if (consumed[i])
            vanished.removeAt(i);
    return moves;
}

QHash<QString, int> duplicateGroups(const QList<MediaFile> &files)
{
    QHash<QString, QList<QString>> idsByKey;
    for (const MediaFile &f : files)
        if (f.sizeBytes > 0)
            idsByKey[key(f)].append(f.id);

    QHash<QString, int> groups;
    int next = 1;
    for (auto it = idsByKey.cbegin(); it != idsByKey.cend(); ++it) {
        if (it.value().size() < 2)
            continue;
        for (const QString &id : it.value())
            groups.insert(id, next);
        ++next;
    }
    return groups;
}

} // namespace DuplicateDetector
