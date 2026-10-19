#include "mpvipcwatcher.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

MpvIpcWatcher::MpvIpcWatcher(const QString &serverPath, QObject *parent)
    : QObject(parent)
    , m_path(serverPath)
{
    m_retry.setInterval(200); // mpv creates the channel shortly after start
    connect(&m_retry, &QTimer::timeout, this, &MpvIpcWatcher::tryConnect);
    connect(&m_socket, &QLocalSocket::connected, this, &MpvIpcWatcher::onConnected);
    connect(&m_socket, &QLocalSocket::readyRead, this, &MpvIpcWatcher::onReadyRead);
}

QString MpvIpcWatcher::uniqueServerPath()
{
    static int counter = 0;
    const QString name = QStringLiteral("matryoshka-mpv-%1-%2")
                             .arg(QCoreApplication::applicationPid()).arg(++counter);
#ifdef Q_OS_WIN
    return QStringLiteral("\\\\.\\pipe\\") + name;
#else
    QString dir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (dir.isEmpty())
        dir = QDir::tempPath();
    const QString path = dir + QLatin1Char('/') + name + QStringLiteral(".sock");
    QFile::remove(path); // a stale socket file would make mpv's bind fail
    return path;
#endif
}

void MpvIpcWatcher::start()
{
    tryConnect();
    m_retry.start();
}

void MpvIpcWatcher::tryConnect()
{
    if (m_socket.state() == QLocalSocket::UnconnectedState)
        m_socket.connectToServer(m_path);
}

void MpvIpcWatcher::onConnected()
{
    m_retry.stop();
    // Property id 1; mpv answers with the current value and every change.
    m_socket.write("{\"command\":[\"observe_property\",1,\"vo-configured\"]}\n");
}

void MpvIpcWatcher::onReadyRead()
{
    m_buffer += m_socket.readAll();
    qsizetype newline;
    while ((newline = m_buffer.indexOf('\n')) >= 0) {
        handleMessage(m_buffer.left(newline));
        m_buffer.remove(0, newline + 1);
    }
}

void MpvIpcWatcher::handleMessage(const QByteArray &line)
{
    const QJsonObject msg = QJsonDocument::fromJson(line).object();
    if (m_reported || msg.value(QStringLiteral("event")).toString() != QLatin1String("property-change"))
        return;
    if (msg.value(QStringLiteral("name")).toString() == QLatin1String("vo-configured")
        && msg.value(QStringLiteral("data")).toBool()) {
        m_reported = true;
        emit windowReady();
    }
}
