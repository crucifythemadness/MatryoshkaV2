#include "instancechannel.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QtConcurrent/QtConcurrentRun>

// The single-instance channel: a second start hands its arguments to the
// running instance, which reports whether the Media Center was asked for.
// The second start runs on its own thread, as it would be its own process:
// its blocking client must not stall the server's event loop.
class TestInstanceChannel : public QObject
{
    Q_OBJECT
private slots:
    void forwardsToRunningInstance();
    void plainStartIsNotMediaCenter();
    void noRunningInstance();
    void separateDataDirsDoNotMeet();

private:
    static bool forwardFromOtherThread(const QString &dataDir, const QStringList &arguments, int timeoutMs);
};

bool TestInstanceChannel::forwardFromOtherThread(const QString &dataDir, const QStringList &arguments, int timeoutMs)
{
    QFuture<bool> sent = QtConcurrent::run([=] { return InstanceChannel(dataDir, arguments).forwardToRunning(timeoutMs); });
    while (!sent.isFinished())
        QTest::qWait(10);   // the server side accepts and reads meanwhile
    return sent.result();
}

void TestInstanceChannel::forwardsToRunningInstance()
{
    QTemporaryDir dir;
    InstanceChannel first(dir.path(), {QStringLiteral("MatryoshkaV2.exe")});
    QVERIFY(first.listen());
    QVERIFY(!first.startInMediaCenter());
    QSignalSpy spy(&first, &InstanceChannel::activationRequested);

    const QStringList args{QStringLiteral("MatryoshkaV2.exe"), QStringLiteral("--mediacenter")};
    QVERIFY(InstanceChannel(dir.path(), args).startInMediaCenter());
    QVERIFY(forwardFromOtherThread(dir.path(), args, 3000));
    QVERIFY(spy.count() == 1 || spy.wait(3000));
    QCOMPARE(spy.first().first().toBool(), true);
}

void TestInstanceChannel::plainStartIsNotMediaCenter()
{
    QTemporaryDir dir;
    InstanceChannel first(dir.path(), {});
    QVERIFY(first.listen());
    QSignalSpy spy(&first, &InstanceChannel::activationRequested);

    QVERIFY(forwardFromOtherThread(dir.path(), {QStringLiteral("MatryoshkaV2.exe")}, 3000));
    QVERIFY(spy.count() == 1 || spy.wait(3000));
    QCOMPARE(spy.first().first().toBool(), false);
}

void TestInstanceChannel::noRunningInstance()
{
    QTemporaryDir dir;
    QVERIFY(!InstanceChannel(dir.path(), {}).forwardToRunning(500));
}

void TestInstanceChannel::separateDataDirsDoNotMeet()
{
    QTemporaryDir a;
    QTemporaryDir b;
    QVERIFY(InstanceChannel::serverName(a.path()) != InstanceChannel::serverName(b.path()));
    QCOMPARE(InstanceChannel::serverName(a.path()), InstanceChannel::serverName(a.path() + QStringLiteral("/")));

    InstanceChannel first(a.path(), {});
    QVERIFY(first.listen());
    QVERIFY(!forwardFromOtherThread(b.path(), {}, 500));
}

QTEST_GUILESS_MAIN(TestInstanceChannel)
#include "tst_instancechannel.moc"
