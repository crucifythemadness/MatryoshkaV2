#include "instancechannel.h"

#include <QCryptographicHash>
#include <QDir>
#include <QLocalServer>
#include <QLocalSocket>
#include <QTimer>

#include <memory>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {
// The message is the argument list, one per line. Anything longer is not ours.
constexpr qint64 kMaxMessageBytes = 8 * 1024;
constexpr int kStaleConnectionMs = 5000;
} // namespace

InstanceChannel::InstanceChannel(const QString &dataDir, const QStringList &arguments, QObject *parent)
    : QObject(parent), m_name(serverName(dataDir)), m_arguments(arguments)
{
}

QString InstanceChannel::serverName(const QString &dataDir)
{
    QString key = QDir::cleanPath(QDir(dataDir).absolutePath());
#ifdef Q_OS_WIN
    key = key.toLower();   // case-insensitive file system: one folder, one name
#endif
    const QByteArray hash = QCryptographicHash::hash(key.toUtf8(), QCryptographicHash::Sha1).toHex();
    return QStringLiteral("matryoshkav2-") + QString::fromLatin1(hash.left(16));
}

bool InstanceChannel::wantsMediaCenter(const QStringList &arguments)
{
    return arguments.contains(QLatin1String(kMediaCenterArg));
}

bool InstanceChannel::listen()
{
    if (m_server)
        return m_server->isListening();
    m_server = new QLocalServer(this);
    m_server->setSocketOptions(QLocalServer::UserAccessOption);
    connect(m_server, &QLocalServer::newConnection, this, &InstanceChannel::acceptConnection);
    if (m_server->listen(m_name))
        return true;
    // Only called while holding the instance lock, so a leftover Unix socket
    // file is from a crashed instance and can go.
    QLocalServer::removeServer(m_name);
    if (m_server->listen(m_name))
        return true;
    qWarning("Single-instance channel unavailable: %s", qPrintable(m_server->errorString()));
    return false;
}

void InstanceChannel::acceptConnection()
{
    while (QLocalSocket *socket = m_server->nextPendingConnection()) {
        auto buffer = std::make_shared<QByteArray>();
        connect(socket, &QLocalSocket::readyRead, socket, [socket, buffer] {
            buffer->append(socket->readAll());
            if (buffer->size() > kMaxMessageBytes)
                socket->abort();
        });
        connect(socket, &QLocalSocket::disconnected, this, [this, socket, buffer] {
            buffer->append(socket->readAll());
            socket->deleteLater();
            if (buffer->size() > kMaxMessageBytes)
                return;
            const QStringList args = QString::fromUtf8(*buffer).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
            emit activationRequested(wantsMediaCenter(args));
        });
        QTimer::singleShot(kStaleConnectionMs, socket, &QLocalSocket::abort);
    }
}

bool InstanceChannel::forwardToRunning(int timeoutMs) const
{
#ifdef Q_OS_WIN
    // This process was started by the user's key press and may take the
    // foreground; it passes that right on, or Windows would only flash the
    // running instance's taskbar button instead of showing its window.
    AllowSetForegroundWindow(ASFW_ANY);
#endif
    QLocalSocket socket;
    socket.connectToServer(m_name);
    if (!socket.waitForConnected(timeoutMs))
        return false;
    socket.write(m_arguments.join(QLatin1Char('\n')).toUtf8());
    if (!socket.waitForBytesWritten(timeoutMs))
        return false;
    socket.disconnectFromServer();
    if (socket.state() != QLocalSocket::UnconnectedState)
        socket.waitForDisconnected(timeoutMs);
    return true;
}
