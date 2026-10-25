#include "folderremap.h"

#include <QTest>

namespace {
MediaFile file(const QString &id, const QString &vol, const QString &path, int plays = 0)
{
    MediaFile f;
    f.id = id;
    f.volumeId = vol;
    f.relativePath = path;
    f.playCount = plays;
    return f;
}
} // namespace

class TestFolderRemap : public QObject
{
    Q_OBJECT
private slots:
    void mapPath();
    void remapsOnlyTheFolder();
    void mergesDuplicatesAtTheTarget();
    void sampleIsSpread();
};

void TestFolderRemap::mapPath()
{
    using FolderRemap::mapPath;
    QCOMPARE(mapPath("Filme", "", "Filme/Dune (2021)/Dune.mkv"), QString("Dune (2021)/Dune.mkv"));
    QCOMPARE(mapPath("", "Filme", "Dune (2021)/Dune.mkv"), QString("Filme/Dune (2021)/Dune.mkv"));
    QCOMPARE(mapPath("Filme", "Video/Filme", "Filme/Dune.mkv"), QString("Video/Filme/Dune.mkv"));
    QCOMPARE(mapPath("Filme", "Neu", "Filme"), QString("Neu"));
#ifdef Q_OS_WIN
    // The part below the folder keeps its stored case, whatever case the folder had.
    QCOMPARE(mapPath("filme", "", "Filme/Dune.mkv"), QString("Dune.mkv"));
#endif
}

void TestFolderRemap::remapsOnlyTheFolder()
{
    QList<MediaFile> files{file("a", "ser:1", "Filme/Heat.mkv", 3), file("b", "ser:1", "Serien/Dark/S01E01.mkv"),
                           file("c", "ser:2", "Filme/Dune.mkv"), file("d", "ser:1", "Filme/Sub/X.mkv")};
    const FolderRemap::Result r = FolderRemap::remapFiles(files, "ser:1", "Filme", "net:nas/filme", "");
    QCOMPARE(r.remapped, 2);
    QCOMPARE(r.mergedDuplicates, 0);
    QCOMPARE(files.at(0).volumeId, QString("net:nas/filme"));
    QCOMPARE(files.at(0).relativePath, QString("Heat.mkv"));
    QCOMPARE(files.at(0).id, QString("a"));                 // identity and history kept
    QCOMPARE(files.at(0).playCount, 3);
    QCOMPARE(files.at(3).relativePath, QString("Sub/X.mkv"));
    QCOMPARE(files.at(1).volumeId, QString("ser:1"));       // other folder on the old volume
    QCOMPARE(files.at(2).volumeId, QString("ser:2"));       // other volume
}

void TestFolderRemap::mergesDuplicatesAtTheTarget()
{
    MediaFile old = file("old", "ser:1", "Filme/Heat.mkv", 2);
    old.tmdbId = 949;
    MediaFile fresh = file("fresh", "net:nas/filme", "heat.mkv", 0);   // scanned on this machine
    fresh.lastPlayedAt = QDateTime(QDate(2026, 10, 23), QTime(20, 0), QTimeZone::UTC);
    QList<MediaFile> files{old, fresh, file("only-here", "net:nas/filme", "Other.mkv")};
    const FolderRemap::Result r = FolderRemap::remapFiles(files, "ser:1", "Filme", "net:nas/filme", "");
    QCOMPARE(r.remapped, 1);
#ifdef Q_OS_WIN
    QCOMPARE(r.mergedDuplicates, 1);                        // "heat.mkv" = "Heat.mkv" on Windows
    QCOMPARE(files.size(), 2);
    QCOMPARE(files.at(0).id, QString("old"));
    QCOMPARE(files.at(0).tmdbId, 949);
    QCOMPARE(files.at(0).playCount, 2);
    QCOMPARE(files.at(0).lastPlayedAt, fresh.lastPlayedAt); // newer play taken over
    QCOMPARE(files.at(1).id, QString("only-here"));
#endif
}

void TestFolderRemap::sampleIsSpread()
{
    QList<MediaFile> files;
    for (int i = 0; i < 20; ++i)
        files.append(file(QString::number(i), "ser:1", QStringLiteral("Filme/%1.mkv").arg(i)));
    files.append(file("other", "ser:1", "Serien/x.mkv"));
    const QList<MediaFile> sample = FolderRemap::sampleFiles(files, "ser:1", "Filme", 5);
    QCOMPARE(sample.size(), 5);
    QCOMPARE(sample.first().id, QString("0"));
    QCOMPARE(sample.last().id, QString("16"));
    QCOMPARE(FolderRemap::sampleFiles(files, "ser:9", "", 5).size(), 0);
    QCOMPARE(FolderRemap::sampleFiles(files, "ser:1", "Serien", 5).size(), 1);
}

QTEST_GUILESS_MAIN(TestFolderRemap)
#include "tst_folderremap.moc"
