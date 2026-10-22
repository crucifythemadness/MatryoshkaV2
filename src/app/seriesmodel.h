#pragma once

#include "librarymodel.h"

#include <QAbstractListModel>
#include <QDateTime>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// The library's episodes grouped into shows (SeriesGrouper), one row per show:
// the Media Center series wall. Rebuilt when the library is replaced; play and
// watched changes only update the rows, so the wall keeps its scroll position.
class SeriesModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(LibraryModel *library READ library WRITE setLibrary NOTIFY libraryChanged)
    // Bumped after every rebuild/refresh; QML bindings on details() depend on it.
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)

public:
    enum Role {
        KeyRole = Qt::UserRole + 1,
        TitleRole,
        YearRole,
        PosterRole,
        OnlineRole,             // at least one episode is playable
        SeasonCountRole,
        EpisodeCountRole,
        UnwatchedCountRole,
        NextLabelRole,          // "S02E05" of the episode to continue with, "" if none
        AddedRole,              // newest episode
        LastPlayedRole,
    };
    Q_ENUM(Role)

    struct Show
    {
        QString key;
        QString title;
        int year = 0;
        int tmdbShowId = 0;
        QList<int> rows;        // library rows, in episode order
        int seasonCount = 0;
        int episodeCount = 0;   // distinct episodes (several files of one count once)
        int unwatchedCount = 0;
        bool online = false;
        QDateTime added;
        QDateTime lastPlayed;
        int nextRow = -1;       // library row to continue with
    };

    explicit SeriesModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    LibraryModel *library() const { return m_library; }
    void setLibrary(LibraryModel *library);
    const Show &show(int row) const { return m_shows.at(row); }
    int revision() const { return m_revision; }

    // Seasons with their episodes and the episode to continue with, for the
    // Media Center show overlay. Empty map if the key is unknown.
    Q_INVOKABLE QVariantMap details(const QString &key) const;
    Q_INVOKABLE QStringList initials(bool onlineOnly) const;
    // A show's key changes when it gets matched on TMDB; an open overlay finds
    // its show again through one of its files.
    Q_INVOKABLE QString keyOfFile(const QString &fileId) const;

signals:
    void libraryChanged();
    void revisionChanged();

private:
    void rebuild();
    void refresh();
    QList<Show> compute() const;
    void summarise(Show &show) const;
    QVariantMap episodeMap(int libraryRow) const;
    QVariantList seasonList(const Show &show) const;

    LibraryModel *m_library = nullptr;
    QList<Show> m_shows;
    QTimer m_refreshTimer;
    int m_revision = 0;
};
