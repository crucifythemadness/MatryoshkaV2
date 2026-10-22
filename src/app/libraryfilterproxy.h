#pragma once

#include "librarymodel.h"
#include "searchquery.h"

#include <QCollator>
#include <QSortFilterProxyModel>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

// Search, facet filters and sorting on top of LibraryModel.
class LibraryFilterProxy : public QSortFilterProxyModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(LibraryModel *library READ library WRITE setLibrary NOTIFY libraryChanged)
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY filterChanged)
    Q_PROPERTY(QStringList resolutions READ resolutions WRITE setResolutions NOTIFY filterChanged)
    Q_PROPERTY(QStringList codecs READ codecs WRITE setCodecs NOTIFY filterChanged)
    Q_PROPERTY(bool hdrOnly READ hdrOnly WRITE setHdrOnly NOTIFY filterChanged)
    Q_PROPERTY(bool onlineOnly READ onlineOnly WRITE setOnlineOnly NOTIFY filterChanged)
    Q_PROPERTY(bool duplicatesOnly READ duplicatesOnly WRITE setDuplicatesOnly NOTIFY filterChanged)
    // "movie" | "episode" | "" (both) - the Movies / Series switch.
    Q_PROPERTY(QString mediaType READ mediaType WRITE setMediaType NOTIFY filterChanged)
    // First letter of the title ("A".."Z", "#" = digits/other, "" = all) - A-Z strip.
    Q_PROPERTY(QString initial READ initial WRITE setInitial NOTIFY filterChanged)
    Q_PROPERTY(QString sortKey READ sortKey WRITE setSortKey NOTIFY sortChanged)
    Q_PROPERTY(bool sortAscending READ sortAscending WRITE setSortAscending NOTIFY sortChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    explicit LibraryFilterProxy(QObject *parent = nullptr);

    LibraryModel *library() const { return m_library; }
    void setLibrary(LibraryModel *library);

    QString query() const { return m_queryText; }
    void setQuery(const QString &text);
    QStringList resolutions() const { return m_resolutions; }
    void setResolutions(const QStringList &values);
    QStringList codecs() const { return m_codecs; }
    void setCodecs(const QStringList &values);
    bool hdrOnly() const { return m_hdrOnly; }
    void setHdrOnly(bool value);
    bool onlineOnly() const { return m_onlineOnly; }
    void setOnlineOnly(bool value);
    bool duplicatesOnly() const { return m_duplicatesOnly; }
    void setDuplicatesOnly(bool value);
    QString mediaType() const { return m_mediaType; }
    void setMediaType(const QString &value);
    QString initial() const { return m_initial; }
    void setInitial(const QString &value);
    static QString initialOf(const QString &title);   // "A".."Z" or "#"

    // "title" | "year" | "resolution" | "codec" | "duration" | "size" | "drive" | "added" | "played"
    // | "episode" | "episodeTitle". Episodes of one show always follow season/episode order.
    QString sortKey() const { return m_sortKey; }
    void setSortKey(const QString &key);
    bool sortAscending() const { return m_sortAscending; }
    void setSortAscending(bool ascending);

    int count() const { return rowCount(); }

    Q_INVOKABLE QString idAt(int proxyRow) const;
    Q_INVOKABLE int rowOfId(const QString &id) const;

signals:
    void libraryChanged();
    void filterChanged();
    void sortChanged();
    void countChanged();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private:
    void refilter();
    void resort();
    int compareRows(int a, int b) const;
    static int episodeOrder(const MediaFile &a, const MediaFile &b);   // 0 unless both are episodes

    LibraryModel *m_library = nullptr;
    QString m_queryText;
    SearchQuery m_query;
    QStringList m_resolutions;
    QStringList m_codecs;
    bool m_hdrOnly = false;
    bool m_onlineOnly = false;
    bool m_duplicatesOnly = false;
    QString m_mediaType;
    QString m_initial;
    QString m_sortKey = QStringLiteral("title");
    bool m_sortAscending = true;
    QCollator m_collator;
};
