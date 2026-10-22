#pragma once

#include "seriesmodel.h"

#include <QCollator>
#include <QSortFilterProxyModel>
#include <QtQml/qqmlregistration.h>

// Filtering and sorting of the Media Center series wall: online shows only,
// the A-Z strip's letter, and the same sort keys as the movie wall.
class SeriesFilterProxy : public QSortFilterProxyModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(SeriesModel *series READ series WRITE setSeries NOTIFY seriesChanged)
    Q_PROPERTY(bool onlineOnly READ onlineOnly WRITE setOnlineOnly NOTIFY filterChanged)
    Q_PROPERTY(QString initial READ initial WRITE setInitial NOTIFY filterChanged)
    // "title" | "added" (newest episode) | "year" | "played" (last played episode)
    Q_PROPERTY(QString sortKey READ sortKey WRITE setSortKey NOTIFY sortChanged)
    Q_PROPERTY(bool sortAscending READ sortAscending WRITE setSortAscending NOTIFY sortChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    explicit SeriesFilterProxy(QObject *parent = nullptr);

    SeriesModel *series() const { return m_series; }
    void setSeries(SeriesModel *series);
    bool onlineOnly() const { return m_onlineOnly; }
    void setOnlineOnly(bool value);
    QString initial() const { return m_initial; }
    void setInitial(const QString &value);
    QString sortKey() const { return m_sortKey; }
    void setSortKey(const QString &key);
    bool sortAscending() const { return m_sortAscending; }
    void setSortAscending(bool ascending);
    int count() const { return rowCount(); }

signals:
    void seriesChanged();
    void filterChanged();
    void sortChanged();
    void countChanged();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private:
    void refilter();
    void resort();

    SeriesModel *m_series = nullptr;
    bool m_onlineOnly = false;
    QString m_initial;
    QString m_sortKey = QStringLiteral("title");
    bool m_sortAscending = true;
    QCollator m_collator;
};
