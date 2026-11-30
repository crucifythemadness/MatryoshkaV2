#include "mpvipcwatcher.h"
#include "playerprofile.h"

#include <QDir>
#include <QLocalServer>
#include <QLocalSocket>
#include <QSignalSpy>
#include <QTest>
#include <QTimer>

// A fake mpv IPC server (QLocalServer) checks the watcher's protocol:
// it must send observe_property for "vo-configured" and report windowReady
// only once the value becomes true.
class TestMpvIpc : public QObject
{
    Q_OBJECT
private slots:
    void reportsWindowReady();
    void retriesUntilServerExists();
    void argumentIsPassedToMpv();
    void reportsPositionWhenMpvQuits();

private:
    static void answerLikeMpv(QLocalServer &server, QByteArray *received);
};

void TestMpvIpc::answerLikeMpv(QLocalServer &server, QByteArray *received)
{
    QObject::connect(&server, &QLocalServer::newConnection, &server, [&server, received]() {
        QLocalSocket *client = server.nextPendingConnection();
        QObject::connect(client, &QLocalSocket::readyRead, client, [client, received]() {
            *received += client->readAll();
            client->write("{\"request_id\":0,\"error\":\"success\"}\n");
            client->write("{\"event\":\"property-change\",\"id\":1,\"name\":\"vo-configured\",\"data\":false}\n");
            client->flush();
            QTimer::singleShot(100, client, [client]() {
                client->write("{\"event\":\"property-change\",\"id\":1,\"name\":\"vo-configured\",\"data\":true}\n");
                client->flush();
            });
        });
    });
}

void TestMpvIpc::reportsWindowReady()
{
    const QString path = MpvIpcWatcher::uniqueServerPath();
    QLocalServer server;
    QVERIFY(server.listen(path));
    QByteArray received;
    answerLikeMpv(server, &received);

    MpvIpcWatcher watcher(path);
    QSignalSpy ready(&watcher, &MpvIpcWatcher::windowReady);
    watcher.start();
    QVERIFY(ready.wait(3000));
    QTest::qWait(200);
    QCOMPARE(ready.count(), 1); // once, and not for "data":false
    QVERIFY(received.contains("observe_property"));
    QVERIFY(received.contains("vo-configured"));
}

void TestMpvIpc::retriesUntilServerExists()
{
    const QString path = MpvIpcWatcher::uniqueServerPath();
    MpvIpcWatcher watcher(path);
    QSignalSpy ready(&watcher, &MpvIpcWatcher::windowReady);
    watcher.start(); // mpv not "started" yet

    QLocalServer server;
    QByteArray received;
    QTimer::singleShot(700, &server, [&]() {
        QVERIFY(server.listen(path));
        answerLikeMpv(server, &received);
    });
    QVERIFY(ready.wait(4000));
}

void TestMpvIpc::argumentIsPassedToMpv()
{
    PlayerSettings s;
    s.kind = PlayerSettings::Kind::Mpv;
    s.fullscreen = false;
    // Only the IPC part is checked; the Audio & Video options sit in between.
    const QStringList args = PlayerProfile::arguments(s, "f.mkv", 0, "/run/x.sock");
    QCOMPARE(args.first(), QStringLiteral("--input-ipc-server=/run/x.sock"));
    QCOMPARE(args.mid(args.size() - 2), QStringList({"--", "f.mkv"}));
    s.extraArguments = "--input-ipc-server=/tmp/mine";  // user's own wins
    const QStringList own = PlayerProfile::arguments(s, "f.mkv", 0, "/run/x.sock");
    QVERIFY(!own.contains(QStringLiteral("--input-ipc-server=/run/x.sock")));
    QCOMPARE(own.mid(own.size() - 3), QStringList({"--input-ipc-server=/tmp/mine", "--", "f.mkv"}));
    s.kind = PlayerSettings::Kind::MpcHc;                // MPC-HC never gets it
    s.extraArguments.clear();
    s.play = false;
    QCOMPARE(PlayerProfile::arguments(s, "C:/f.mkv", 0, "\\\\.\\pipe\\x"), QStringList({QDir::toNativeSeparators("C:/f.mkv")}));
}

// mpv answers get_property time-pos and announces the duration; when it quits
// (closes the channel) the watcher reports the last position it saw.
void TestMpvIpc::reportsPositionWhenMpvQuits()
{
    const QString path = MpvIpcWatcher::uniqueServerPath();
    QLocalServer server;
    QVERIFY(server.listen(path));
    QLocalSocket *client = nullptr;
    connect(&server, &QLocalServer::newConnection, this, [&]() {
        client = server.nextPendingConnection();
        connect(client, &QLocalSocket::readyRead, client, [&]() {
            const QByteArray in = client->readAll();
            if (in.contains("\"duration\""))
                client->write("{\"event\":\"property-change\",\"id\":2,\"name\":\"duration\",\"data\":5400.25}\n");
            if (in.contains("time-pos"))
                client->write("{\"data\":1234.5,\"request_id\":3,\"error\":\"success\"}\n");
            client->flush();
        });
    });

    MpvIpcWatcher watcher(path);
    QSignalSpy stopped(&watcher, &MpvIpcWatcher::stopped);
    watcher.start();
    QTRY_VERIFY_WITH_TIMEOUT(watcher.positionMs() == 1234500, 4000);
    QCOMPARE(watcher.durationMs(), qint64(5400250));
    QVERIFY(stopped.isEmpty());
    client->disconnectFromServer();   // mpv quits
    QVERIFY(stopped.wait(3000));
    QCOMPARE(stopped.at(0).at(0).toLongLong(), qint64(1234500));
    QCOMPARE(stopped.at(0).at(1).toLongLong(), qint64(5400250));
}

QTEST_GUILESS_MAIN(TestMpvIpc)
#include "tst_mpvipc.moc"
