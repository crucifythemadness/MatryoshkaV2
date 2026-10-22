#include "libraryfilterproxy.h"

#include "librarymodel.h"
#include "seriesgrouper.h"

namespace {
int resolutionRank(const QString &badge)
{
    if (badge == QLatin1String("4K")) return 4;
    if (badge == QLatin1String("1080p")) return 3;
    if (badge == QLatin1String("720p")) return 2;
    if (badge == QLatin1String("SD")) return 1;
    return 0;
}

template<typename T>
int cmp(const T &a, const T &b)
{
    return a < b ? -1 : (b < a ? 1 : 0);
}
} // namespace

LibraryFilterProxy::LibraryFilterProxy(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    m_collator.setNumericMode(true);              // "Rocky 2" before "Rocky 10"
    m_collator.setCaseSensitivity(Qt::CaseInsensitive);
    setDynamicSortFilter(false);                  // re-sorted explicitly (cheaper on resets)
    connect(this, &QAbstractItemModel::modelReset, this, &LibraryFilterProxy::countChanged);
    connect(this, &QAbstractItemModel::rowsInserted, this, &LibraryFilterProxy::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &LibraryFilterProxy::countChanged);
}

void LibraryFilterProxy::setLibrary(LibraryModel *library)
{
    if (m_library == library)
        return;
    if (m_library)
        disconnect(m_library, nullptr, this, nullptr);
    m_library = library;
    setSourceModel(library);
    if (m_library) {
        connect(m_library, &QAbstractItemModel::modelReset, this, &LibraryFilterProxy::resort);
        connect(m_library, &LibraryModel::onlineStateChanged, this, &LibraryFilterProxy::refilter);
    }
    resort();
    emit libraryChanged();
}

// ── Filter ───────────────────────────────────────────────────────────────

void LibraryFilterProxy::setQuery(const QString &text)
{
    if (text == m_queryText)
        return;
    m_queryText = text;
    m_query = SearchQuery(text);
    refilter();
}

void LibraryFilterProxy::setResolutions(const QStringList &values)
{
    if (values != m_resolutions) { m_resolutions = values; refilter(); }
}

void LibraryFilterProxy::setCodecs(const QStringList &values)
{
    if (values != m_codecs) { m_codecs = values; refilter(); }
}

void LibraryFilterProxy::setHdrOnly(bool value)
{
    if (value != m_hdrOnly) { m_hdrOnly = value; refilter(); }
}

void LibraryFilterProxy::setOnlineOnly(bool value)
{
    if (value != m_onlineOnly) { m_onlineOnly = value; refilter(); }
}

void LibraryFilterProxy::setDuplicatesOnly(bool value)
{
    if (value != m_duplicatesOnly) { m_duplicatesOnly = value; refilter(); }
}

void LibraryFilterProxy::setMediaType(const QString &value)
{
    if (value != m_mediaType) { m_mediaType = value; refilter(); }
}

void LibraryFilterProxy::setInitial(const QString &value)
{
    if (value != m_initial) { m_initial = value; refilter(); }
}

QString LibraryFilterProxy::initialOf(const QString &title)
{
    // Leading articles are kept: "The Rip" is found under T, as written.
    for (const QChar c : title) {
        if (!c.isLetterOrNumber())
            continue;
        // Umlauts etc. sort under their base letter: "Ä" -> "A".
        const QString base = QString(c).normalized(QString::NormalizationForm_D).left(1).toUpper();
        return (base.size() == 1 && base.at(0) >= u'A' && base.at(0) <= u'Z') ? base : QStringLiteral("#");
    }
    return QStringLiteral("#");
}

void LibraryFilterProxy::refilter()
{
    beginFilterChange();
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
    emit filterChanged();
    emit countChanged();
}

bool LibraryFilterProxy::filterAcceptsRow(int sourceRow, const QModelIndex &) const
{
    if (!m_library)
        return false;
    const LibraryEntry &e = m_library->entry(sourceRow);
    if (!m_mediaType.isEmpty() && e.file.mediaType != m_mediaType)
        return false;
    const bool online = m_library->isOnline(sourceRow);
    if (m_onlineOnly && !online)
        return false;
    if (m_hdrOnly && e.hdr.isEmpty())
        return false;
    if (m_duplicatesOnly && e.duplicateGroup == 0)
        return false;
    if (!m_resolutions.isEmpty() && !m_resolutions.contains(e.resolution))
        return false;
    if (!m_codecs.isEmpty() && !m_codecs.contains(e.codec))
        return false;
    if (!m_initial.isEmpty() && initialOf(e.displayTitle) != m_initial)
        return false;
    return m_query.matches(e, online);
}

// ── Sort ─────────────────────────────────────────────────────────────────

void LibraryFilterProxy::setSortKey(const QString &key)
{
    if (key != m_sortKey) { m_sortKey = key; resort(); emit sortChanged(); }
}

void LibraryFilterProxy::setSortAscending(bool ascending)
{
    if (ascending != m_sortAscending) { m_sortAscending = ascending; resort(); emit sortChanged(); }
}

void LibraryFilterProxy::resort()
{
    invalidate();
    sort(0, m_sortAscending ? Qt::AscendingOrder : Qt::DescendingOrder);
    emit countChanged();
}

int LibraryFilterProxy::compareRows(int a, int b) const
{
    const MediaFile &fa = m_library->entry(a).file;
    const MediaFile &fb = m_library->entry(b).file;
    if (m_sortKey == QLatin1String("year"))
        return cmp(m_library->entry(a).displayYear, m_library->entry(b).displayYear);
    if (m_sortKey == QLatin1String("resolution"))
        return cmp(resolutionRank(m_library->entry(a).resolution), resolutionRank(m_library->entry(b).resolution));
    if (m_sortKey == QLatin1String("codec")) return m_collator.compare(m_library->entry(a).codec, m_library->entry(b).codec);
    if (m_sortKey == QLatin1String("duration")) return cmp(fa.durationMs, fb.durationMs);
    if (m_sortKey == QLatin1String("size")) return cmp(fa.sizeBytes, fb.sizeBytes);
    if (m_sortKey == QLatin1String("added")) return cmp(fa.addedAt, fb.addedAt);
    if (m_sortKey == QLatin1String("played")) return cmp(fa.lastPlayedAt, fb.lastPlayedAt);
    if (m_sortKey == QLatin1String("drive"))
        return m_collator.compare(m_library->data(m_library->index(a), LibraryModel::VolumeNameRole).toString(),
                                  m_library->data(m_library->index(b), LibraryModel::VolumeNameRole).toString());
    if (m_sortKey == QLatin1String("episode"))
        return episodeOrder(fa, fb);
    if (m_sortKey == QLatin1String("episodeTitle"))
        return m_collator.compare(m_library->entry(a).episodeTitle, m_library->entry(b).episodeTitle);
    return 0;
}

int LibraryFilterProxy::episodeOrder(const MediaFile &a, const MediaFile &b)
{
    if (!a.isEpisode() || !b.isEpisode())
        return 0;
    return SeriesGrouper::lessEpisode(a, b) ? -1 : (SeriesGrouper::lessEpisode(b, a) ? 1 : 0);
}

bool LibraryFilterProxy::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    if (!m_library)
        return false;
    const LibraryEntry &a = m_library->entry(left.row());
    const LibraryEntry &b = m_library->entry(right.row());
    int c = compareRows(left.row(), right.row());
    if (c == 0) // title as tie-breaker (and the default key); episodes: show, then S/E
        c = m_collator.compare(a.displayTitle, b.displayTitle);
    if (c == 0)
        c = cmp(a.displayYear, b.displayYear);
    if (c == 0)
        c = episodeOrder(a.file, b.file);
    return c < 0;
}

// ── Row helpers ──────────────────────────────────────────────────────────

QString LibraryFilterProxy::idAt(int proxyRow) const
{
    if (!m_library || proxyRow < 0 || proxyRow >= rowCount())
        return QString();
    return m_library->entry(mapToSource(index(proxyRow, 0)).row()).file.id;
}

int LibraryFilterProxy::rowOfId(const QString &id) const
{
    for (int r = 0; r < rowCount(); ++r)
        if (idAt(r) == id)
            return r;
    return -1;
}
