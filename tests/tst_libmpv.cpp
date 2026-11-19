#include "libmpv.h"

#include <QCoreApplication>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

// libmpv is optional: a missing or wrong library must be reported, never crash.
// When the build folder has the real one (Windows: copied by CMake), it must load.
class TestLibMpv : public QObject
{
    Q_OBJECT
private slots:
    void missingLibraryIsReported();
    void wrongLibraryIsRejected();
    void bundledLibraryLoads();
};

void TestLibMpv::missingLibraryIsReported()
{
    QTemporaryDir dir;
    QString error;
    QVERIFY(!LibMpv::tryLoad({dir.filePath("libmpv-2.dll")}, &error));
    QVERIFY(!error.isEmpty());
}

void TestLibMpv::wrongLibraryIsRejected()
{
    QTemporaryDir dir;
    const QString fake = dir.filePath("libmpv-2.dll");
    QFile f(fake);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write("not a library");
    f.close();
    QString error;
    QVERIFY(!LibMpv::tryLoad({fake}, &error));
    QVERIFY(!error.isEmpty());
}

void TestLibMpv::bundledLibraryLoads()
{
#ifdef Q_OS_WIN
    const QString bundled = QCoreApplication::applicationDirPath() + "/libmpv-2.dll";
    if (!QFile::exists(bundled))
        QSKIP("libmpv-2.dll not in the build folder (scripts/fetch-libmpv.ps1)");
    QVERIFY(LibMpv::isAvailable());
    QVERIFY(LibMpv::versionText().startsWith("client API 2."));
#else
    if (!LibMpv::isAvailable())
        QSKIP("libmpv.so.2 not installed");
    QVERIFY(LibMpv::versionText().startsWith("client API 2."));
#endif
}

QTEST_GUILESS_MAIN(TestLibMpv)
#include "tst_libmpv.moc"
