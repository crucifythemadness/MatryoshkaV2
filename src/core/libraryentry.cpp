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

QStringList showSearchTerms(const TmdbShow &s)
{
    QStringList terms{s.name, s.originalName};
    terms << s.genres << s.creators;
    for (const TmdbMovie::CastMember &c : s.cast)
        terms << c.name;
    return terms;
}

// Episodes: the TMDB show name and episode title win over the parsed ones.
void applyShow(LibraryEntry &e, const TmdbShow &show)
{
    if (!show.name.isEmpty())
        e.displayTitle = show.name;
    if (show.year() > 0)
        e.displayYear = show.year();
    if (const TmdbEpisode *ep = show.episode(e.file.season, e.file.episode); ep && !ep->name.isEmpty())
        e.episodeTitle = ep->name;
}
} // namespace

LibraryEntry LibraryEntry::from(const MediaFile &file, const QString &volumeName, const TmdbMovie *movie,
                                const TmdbShow *show)
{
    if (file.isEpisode())
        movie = nullptr;
    else
        show = nullptr;
    LibraryEntry e;
    e.file = file;
    e.episodeLabel = file.episodeLabel();
    e.episodeTitle = file.episodeTitle;
    e.displayTitle = (movie && !movie->title.isEmpty()) ? movie->title : file.title;
    e.displayYear = (movie && movie->year() > 0) ? movie->year() : file.year;
    if (show)
        applyShow(e, *show);
    e.resolution = BadgeClassifier::resolution(file.video);
    e.codec = BadgeClassifier::codec(file.video);
    e.hdr = BadgeClassifier::hdr(file.video);
    e.audioLanguages = distinctLanguages(file.audio);
    e.subtitleLanguages = distinctLanguages(file.subtitles);
    QStringList terms{file.title, e.displayYear > 0 ? QString::number(e.displayYear) : QString(),
                      file.fileName(), file.folderName(), volumeName};
    if (movie)
        terms << movieSearchTerms(*movie);
    if (show)
        terms << showSearchTerms(*show);
    if (file.isEpisode())
        terms << e.displayTitle << e.episodeLabel << e.episodeTitle;   // "s01e02" finds the episode
    e.searchKey = terms.join(QLatin1Char(' ')).toLower();
    return e;
}
