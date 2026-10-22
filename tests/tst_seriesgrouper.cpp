#include "seriesgrouper.h"

#include <QTest>

namespace {
MediaFile episode(const QString &show, int year, int season, int ep, const QString &name = QString())
{
    MediaFile f;
    f.id = QStringLiteral("%1-%2-%3-%4").arg(show).arg(year).arg(season).arg(ep) + name;
    f.mediaType = "episode";
    f.showTitle = show;
    f.showYear = year;
    f.season = season;
    f.episode = ep;
    f.relativePath = show + "/" + (name.isEmpty() ? f.id : name) + ".mkv";
    return f;
}

QList<SeriesGrouper::ShowGroup> groupOf(const QList<MediaFile> &files)
{
    return SeriesGrouper::group(int(files.size()), [&](int i) -> const MediaFile & { return files.at(i); });
}

SeriesGrouper::EpisodeState state(int season, int ep, bool watched, bool online = true)
{
    return {season, ep, watched, online};
}
} // namespace

class TestSeriesGrouper : public QObject
{
    Q_OBJECT
private slots:
    void groupsByShow();
    void yearlessJoinsSoleYear();
    void episodeOrder();
    void matchedShowsGroupById();
    void propagatesShowIds();
    void nextUp();
};

void TestSeriesGrouper::groupsByShow()
{
    MediaFile movie;
    movie.relativePath = "Heat.mkv";
    const QList<MediaFile> files{episode("Dark", 2017, 1, 2), movie, episode("dark", 2017, 1, 1),
                                 episode("Lost", 2004, 1, 1)};
    const auto groups = groupOf(files);
    QCOMPARE(groups.size(), 2);
    QCOMPARE(groups.at(0).key, QString("s:dark|2017"));
    QCOMPARE(groups.at(0).rows, (QList<int>{2, 0}));   // sorted by episode
    QCOMPARE(groups.at(1).title, QString("Lost"));
}

void TestSeriesGrouper::yearlessJoinsSoleYear()
{
    const QList<MediaFile> one{episode("Dark", 0, 1, 1), episode("Dark", 2017, 1, 2)};
    QCOMPARE(groupOf(one).size(), 1);
    // Two shows of the same name with different years: the yearless one stays apart.
    const QList<MediaFile> two{episode("Doctor Who", 0, 1, 1), episode("Doctor Who", 1963, 1, 1),
                               episode("Doctor Who", 2005, 1, 1)};
    QCOMPARE(groupOf(two).size(), 3);
}

void TestSeriesGrouper::episodeOrder()
{
    const QList<MediaFile> files{episode("A", 0, 0, 1), episode("A", 0, 2, 1), episode("A", 0, 1, 10),
                                 episode("A", 0, 1, 2)};
    const auto groups = groupOf(files);
    QCOMPARE(groups.first().rows, (QList<int>{3, 2, 1, 0}));   // S01E02, S01E10, S02E01, Specials
}

void TestSeriesGrouper::matchedShowsGroupById()
{
    MediaFile a = episode("Haus des Geldes", 2017, 1, 1);
    MediaFile b = episode("Money Heist", 2017, 1, 2);
    a.tmdbShowId = b.tmdbShowId = 71446;
    const auto groups = groupOf({a, b});
    QCOMPARE(groups.size(), 1);
    QCOMPARE(groups.first().key, QString("tv:71446"));
}

void TestSeriesGrouper::propagatesShowIds()
{
    MediaFile matched = episode("Dark", 2017, 1, 1);
    matched.tmdbShowId = 70523;
    MediaFile manual = episode("Dark", 2017, 1, 3);
    manual.tmdbManual = true;   // "Not on TMDB" is kept
    QList<MediaFile> files{matched, episode("Dark", 2017, 1, 2), manual, episode("Lost", 2004, 1, 1)};
    QCOMPARE(SeriesGrouper::propagateShowIds(files), 1);
    QCOMPARE(files.at(1).tmdbShowId, 70523);
    QCOMPARE(files.at(2).tmdbShowId, 0);
    QCOMPARE(files.at(3).tmdbShowId, 0);
}

void TestSeriesGrouper::nextUp()
{
    using SeriesGrouper::nextUp;
    QCOMPARE(nextUp({state(1, 1, false), state(1, 2, false)}), 0);                       // nothing watched
    QCOMPARE(nextUp({state(1, 1, true), state(1, 2, false), state(1, 3, false)}), 1);    // after the last watched
    QCOMPARE(nextUp({state(1, 1, false), state(1, 2, true), state(1, 3, false)}), 2);    // skipped one stays behind
    QCOMPARE(nextUp({state(1, 1, false), state(1, 2, true)}), 0);                        // wraps to the gap
    QCOMPARE(nextUp({state(1, 1, true), state(1, 2, true)}), -1);                        // all watched
    QCOMPARE(nextUp({state(1, 1, true), state(1, 2, false, false), state(1, 3, false)}), 2);   // offline skipped
    QCOMPARE(nextUp({state(1, 1, true), state(0, 1, false)}), -1);                       // specials never next
    // Two files of S01E02, one watched: the episode counts as watched.
    QCOMPARE(nextUp({state(1, 1, true), state(1, 2, true), state(1, 2, false), state(1, 3, false)}), 3);
}

QTEST_GUILESS_MAIN(TestSeriesGrouper)
#include "tst_seriesgrouper.moc"
