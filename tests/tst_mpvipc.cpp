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
    QCOMPARE(PlayerProfile::arguments(s, "f.mkv", 0, "/run/x.sock"),
             QStringList({"--input-ipc-server=/run/x.sock", "--", "f.mkv"}));
    s.extraArguments = "--input-ipc-server=/tmp/mine";  // user's own wins
    QCOMPARE(PlayerProfile::arguments(s, "f.mkv", 0, "/run/x.sock"),
             QStringList({"--input-ipc-server=/tmp/mine", "--", "f.mkv"}));
    s.kind = PlayerSettings::Kind::MpcHc;                // MPC-HC never gets it
    s.extraArguments.clear();
    s.play = false;
    QCOMPARE(PlayerProfile::arguments(s, "C:/f.mkv", 0, "\\\\.\\pipe\\x"), QStringList({QDir::toNativeSeparators("C:/f.mkv")}));
}

QTEST_GUILESS_MAIN(TestMpvIpc)
#include "tst_mpvipc.moc"
