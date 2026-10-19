#pragma once

#include <QJsonArray>
#include <QString>

// One entry of a TMDB search result.
struct TmdbSearchResult
{
    int id = 0;
    QString title;
    QString originalTitle;
    QString releaseDate;
    QString overview;
    QString posterPath;
    double popularity = 0;

    int year() const { return releaseDate.left(4).toInt(); }
    static QList<TmdbSearchResult> fromSearchJson(const QJsonArray &results);
};

// Picks the TMDB movie that belongs to a file's parsed title + year.
// Titles are compared normalised (case, accents, umlauts written as ae/oe/ue,
// punctuation), so "Kraehen" matches "Krähen" and "Avatar - Fire and Ash"
// matches "Avatar: Fire and Ash". A match needs a very similar title (>= 0.8)
// and, if the file's year is known, a release year within one year - so a
// remake with the same title is never picked for the original.
namespace TmdbMatcher {

QString normalize(const QString &title);
double similarity(const QString &a, const QString &b);       // 0..1 on normalised titles

// Score 0..1 of one candidate; 0 if it does not qualify.
double score(const TmdbSearchResult &candidate, const QString &title, int year);

// Best qualifying candidate's index, or -1.
int bestMatch(const QList<TmdbSearchResult> &candidates, const QString &title, int year);

} // namespace TmdbMatcher
