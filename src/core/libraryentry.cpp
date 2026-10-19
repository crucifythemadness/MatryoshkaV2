#include "libraryentry.h"

#include "badgeclassifier.h"

namespace {
template<typename Track>
QStringList distinctLanguages(const QList<Track> &tracks)
{
    QStringList langs;
    for (const Track &t : tracks)
        if (!t.language.isEmpty() && !langs.contains(t.language))
            langs.append(t.language);
    return langs;
}

QStringList movieSearchTerms(const TmdbMovie &m)
{
    QStringList terms{m.title, m.originalTitle};
    terms << m.genres << m.directors;
    for (const TmdbMovie::CastMember &c : m.cast)
        terms << c.name;
    return terms;
}
} // namespace

LibraryEntry LibraryEntry::from(const MediaFile &file, const QString &volumeName, const TmdbMovie *movie)
{
    LibraryEntry e;
    e.file = file;
    e.displayTitle = (movie && !movie->title.isEmpty()) ? movie->title : file.title;
    e.displayYear = (movie && movie->year() > 0) ? movie->year() : file.year;
    e.resolution = BadgeClassifier::resolution(file.video);
    e.codec = BadgeClassifier::codec(file.video);
    e.hdr = BadgeClassifier::hdr(file.video);
    e.audioLanguages = distinctLanguages(file.audio);
    e.subtitleLanguages = distinctLanguages(file.subtitles);
    QStringList terms{file.title, e.displayYear > 0 ? QString::number(e.displayYear) : QString(),
                      file.fileName(), file.folderName(), volumeName};
    if (movie)
        terms << movieSearchTerms(*movie);
    e.searchKey = terms.join(QLatin1Char(' ')).toLower();
    return e;
}
