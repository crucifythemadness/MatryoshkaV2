#include "mpvipcwatcher.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

namespace {
// Property / request ids of our messages.
constexpr int kVoConfigured = 1;
constexpr int kDuration = 2;
constexpr int kTimePosRequest = 3;
} // namespace

MpvIpcWatcher::MpvIpcWatcher(const QString &serverPath, QObject *parent)
    : QObject(parent)
    , m_path(serverPath)
{
    m_retry.setInterval(200); // mpv creates the channel shortly after start
    connect(&m_retry, &QTimer::timeout, this, &MpvIpcWatcher::tryConnect);
    // time-pos changes with every frame; observing it would flood the channel.
    m_poll.setInterval(kPositionPollMs);
    connect(&m_poll, &QTimer::timeout, this, [this]() {
        m_socket.write(QByteArrayLiteral("{\"command\":[\"get_property\",\"time-pos\"],\"request_id\":")
                       + QByteArray::number(kTimePosRequest) + "}\n");
    });
    connect(&m_socket, &QLocalSocket::connected, this, &MpvIpcWatcher::onConnected);
    connect(&m_socket, &QLocalSocket::disconnected, this, &MpvIpcWatcher::onDisconnected);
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
    m_connectStartMs = QDateTime::currentMSecsSinceEpoch();
    tryConnect();
    m_retry.start();
}

void MpvIpcWatcher::tryConnect()
{
    if (QDateTime::currentMSecsSinceEpoch() - m_connectStartMs > kConnectTimeoutMs) {
        m_retry.stop();   // mpv never opened the channel (failed, or quit at once)
        return;
    }
    if (m_socket.state() == QLocalSocket::UnconnectedState)
        m_socket.connectToServer(m_path);
}

void MpvIpcWatcher::onConnected()
{
    m_retry.stop();
    m_connected = true;
    // mpv answers with the current value and every change.
    m_socket.write("{\"command\":[\"observe_property\"," + QByteArray::number(kVoConfigured)
                   + ",\"vo-configured\"]}\n");
    m_socket.write("{\"command\":[\"observe_property\"," + QByteArray::number(kDuration)
                   + ",\"duration\"]}\n");
    m_poll.start();
}

void MpvIpcWatcher::onDisconnected()
{
    m_poll.stop();
    if (!m_connected)
        return;   // a failed attempt while mpv is still starting
    m_connected = false;
    emit stopped(m_positionMs, m_durationMs);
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
    if (msg.value(QStringLiteral("request_id")).toInt() == kTimePosRequest) {
        // "property unavailable" while a file is loading: keep the last value.
        if (msg.value(QStringLiteral("error")).toString() == QLatin1String("success"))
            m_positionMs = qint64(msg.value(QStringLiteral("data")).toDouble() * 1000.0);
        return;
    }
    if (msg.value(QStringLiteral("event")).toString() != QLatin1String("property-change"))
        return;
    const QString name = msg.value(QStringLiteral("name")).toString();
    if (name == QLatin1String("duration")) {
        m_durationMs = qint64(msg.value(QStringLiteral("data")).toDouble() * 1000.0);
    } else if (name == QLatin1String("vo-configured") && !m_reported
               && msg.value(QStringLiteral("data")).toBool()) {
        m_reported = true;
        emit windowReady();
    }
}
