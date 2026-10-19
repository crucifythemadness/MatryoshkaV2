#include "mediainforeader.h"

#include <QTest>

// Needs MediaInfoLib: the shipped DLL is copied next to the test executable
// by CMake on Windows. MATRYOSHKA_TEST_MKV (optional) points to a real file.
class TestMediaInfoReader : public QObject
{
    Q_OBJECT
private slots:
    void loads();
    void readsRealFile();
    void missingFile();
};

void TestMediaInfoReader::loads()
{
    if (!MediaInfoReader::isAvailable())
        QSKIP("MediaInfoLib not found");
    QVERIFY(MediaInfoReader::version().contains("MediaInfoLib"));
    QVERIFY(!MediaInfoReader::loadedFrom().isEmpty());
}

void TestMediaInfoReader::readsRealFile()
{
    const QString path = qEnvironmentVariable("MATRYOSHKA_TEST_MKV");
    if (path.isEmpty() || !MediaInfoReader::isAvailable())
        QSKIP("Set MATRYOSHKA_TEST_MKV to a .mkv file to run this test");
    const auto f = MediaInfoReader::read(path);
    QVERIFY(f.has_value());
    QVERIFY(f->hasMediaInfo);
    QVERIFY(f->video.width > 0);
    QVERIFY(f->durationMs > 60000);
    QVERIFY(!f->audio.isEmpty());
    qInfo() << f->video.width << "x" << f->video.height << f->video.format << f->video.hdrFormat
            << f->durationMs << "ms audio:" << f->audio.size() << f->audio.first().language
            << f->audio.first().format << "subs:" << f->subtitles.size();
}

void TestMediaInfoReader::missingFile()
{
    if (!MediaInfoReader::isAvailable())
        QSKIP("MediaInfoLib not found");
    QVERIFY(!MediaInfoReader::read("Z:/does/not/exist.mkv").has_value());
}

QTEST_GUILESS_MAIN(TestMediaInfoReader)
#include "tst_mediainforeader.moc"
