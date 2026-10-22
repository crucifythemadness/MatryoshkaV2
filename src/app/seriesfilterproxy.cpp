#include "seriesfilterproxy.h"

#include "libraryfilterproxy.h"

SeriesFilterProxy::SeriesFilterProxy(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    m_collator.setNumericMode(true);
    m_collator.setCaseSensitivity(Qt::CaseInsensitive);
    // Few rows (one per show): keep sorted and filtered on every change, so a
    // played episode moves its show under "Last played" right away.
    setDynamicSortFilter(true);
    connect(this, &QAbstractItemModel::modelReset, this, &SeriesFilterProxy::countChanged);
    connect(this, &QAbstractItemModel::rowsInserted, this, &SeriesFilterProxy::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &SeriesFilterProxy::countChanged);
    connect(this, &QAbstractItemModel::layoutChanged, this, &SeriesFilterProxy::countChanged);
}

void SeriesFilterProxy::setSeries(SeriesModel *series)
{
    if (m_series == series)
        return;
    m_series = series;
    setSourceModel(series);
    resort();
    emit seriesChanged();
}

void SeriesFilterProxy::setOnlineOnly(bool value)
{
    if (value != m_onlineOnly) { m_onlineOnly = value; refilter(); }
}

void SeriesFilterProxy::setInitial(const QString &value)
{
    if (value != m_initial) { m_initial = value; refilter(); }
}

void SeriesFilterProxy::setSortKey(const QString &key)
{
    if (key != m_sortKey) { m_sortKey = key; resort(); emit sortChanged(); }
}

void SeriesFilterProxy::setSortAscending(bool ascending)
{
    if (ascending != m_sortAscending) { m_sortAscending = ascending; resort(); emit sortChanged(); }
}

void SeriesFilterProxy::refilter()
{
    beginFilterChange();
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
    emit filterChanged();
    emit countChanged();
}

void SeriesFilterProxy::resort()
{
    invalidate();
    sort(0, m_sortAscending ? Qt::AscendingOrder : Qt::DescendingOrder);
    emit countChanged();
}

bool SeriesFilterProxy::filterAcceptsRow(int sourceRow, const QModelIndex &) const
{
    if (!m_series)
        return false;
    const SeriesModel::Show &s = m_series->show(sourceRow);
    if (m_onlineOnly && !s.online)
        return false;
    return m_initial.isEmpty() || LibraryFilterProxy::initialOf(s.title) == m_initial;
}

bool SeriesFilterProxy::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    if (!m_series)
        return false;
    const SeriesModel::Show &a = m_series->show(left.row());
    const SeriesModel::Show &b = m_series->show(right.row());
    int c = 0;
    if (m_sortKey == QLatin1String("added"))
        c = a.added < b.added ? -1 : (b.added < a.added ? 1 : 0);
    else if (m_sortKey == QLatin1String("year"))
        c = a.year - b.year;
    else if (m_sortKey == QLatin1String("played"))
        c = a.lastPlayed < b.lastPlayed ? -1 : (b.lastPlayed < a.lastPlayed ? 1 : 0);
    if (c == 0)   // title as tie-breaker (and the default key)
        c = m_collator.compare(a.title, b.title);
    return c < 0;
}
