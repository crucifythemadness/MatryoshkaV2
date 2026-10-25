#include "wakecontroller.h"

#include "wakeonlan.h"

#include <QHostInfo>
#include <QTcpSocket>

namespace {
constexpr int kResendEverySeconds = 15;   // a packet may get lost; it costs nothing
constexpr int kConnectTimeoutMs = 2000;
}

WakeController::WakeController(QObject *parent)
    : QObject(parent)
{
    // Test override: wait shorter than 60 s.
    const int timeout = qEnvironmentVariableIntValue("MATRYOSHKA_WAKE_TIMEOUT");
    if (timeout > 0)
        m_timeout = timeout;
    m_ticker.setInterval(1000);
    connect(&m_ticker, &QTimer::timeout, this, &WakeController::tick);
    m_probe.setInterval(3000);
    connect(&m_probe, &QTimer::timeout, this, &WakeController::probeHost);
}

void WakeController::setFolders(FoldersModel *folders)
{
    if (m_folders == folders)
        return;
    if (m_folders)
        disconnect(m_folders, nullptr, this, nullptr);
    m_folders = folders;
    if (m_folders)
        connect(m_folders, &FoldersModel::statusChanged, this, &WakeController::checkOnline);
    emit foldersChanged();
}

void WakeController::prepare(const QString &volumeId)
{
    if (!m_folders)
        return;
    cancel();
    const QVariantMap info = m_folders->hostInfo(volumeId);
    m_volumeId = volumeId;
    m_host = info.value("host").toString();
    m_shareName = info.value("shareName").toString();
    m_sharePath = info.value("path").toString();
    m_ip = info.value("ip").toString();
    m_mac = info.value("mac").toString();
    m_macLearned = info.value("learned").toBool();
    m_error.clear();
    m_elapsed = 0;
    m_state = QStringLiteral("idle");
    emit changed();
    // The name may still resolve while the machine sleeps (DNS, router): show it.
    QHostInfo::lookupHost(m_host, this, [this, host = m_host](const QHostInfo &result) {
        if (host != m_host)
            return;
        for (const QHostAddress &a : result.addresses()) {
            if (a.protocol() == QAbstractSocket::IPv4Protocol) {
                m_ip = a.toString();
                emit changed();
                return;
            }
        }
    });
}

QString WakeController::wake(const QString &macText)
{
    if (!m_folders || m_host.isEmpty())
        return tr("This folder is not on a network share.");
    const QString error = m_folders->setHostMac(m_host, macText);
    if (!error.isEmpty())
        return error;
    m_macBytes = *WakeOnLan::parseMac(macText);
    m_mac = WakeOnLan::formatMac(m_macBytes);
    m_elapsed = 0;
    m_error.clear();
    if (WakeOnLan::send(m_macBytes) == 0) {
        m_error = tr("The wake-up packet could not be sent. Is this computer connected to the network?");
        stop(QStringLiteral("error"));
        return QString();
    }
    m_state = QStringLiteral("waiting");
    m_ticker.start();
    m_probe.start();
    emit changed();
    return QString();
}

void WakeController::cancel()
{
    if (m_state == QLatin1String("waiting"))
        stop(QStringLiteral("idle"));
}

void WakeController::stop(const QString &state)
{
    m_ticker.stop();
    m_probe.stop();
    m_state = state;
    emit changed();
}

void WakeController::tick()
{
    ++m_elapsed;
    if (m_elapsed >= m_timeout) {
        stop(QStringLiteral("timeout"));
        emit finished(false, m_host);
        return;
    }
    if (m_elapsed % kResendEverySeconds == 0)
        WakeOnLan::send(m_macBytes);
    emit changed();
}

// Once the machine answers on its file-sharing port, the drive check is fast
// again: ask for one now instead of waiting for the next 10 s cycle.
void WakeController::probeHost()
{
    const QString target = m_ip.isEmpty() ? m_host : m_ip;
    for (const quint16 port : {quint16(445), quint16(2049)}) {
        auto *socket = new QTcpSocket(this);
        connect(socket, &QTcpSocket::connected, this, [this, socket]() {
            socket->abort();
            if (m_state == QLatin1String("waiting") && m_folders)
                m_folders->refresh();
        });
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        connect(socket, &QTcpSocket::errorOccurred, socket, &QObject::deleteLater);
        QTimer::singleShot(kConnectTimeoutMs, socket, [socket]() { socket->abort(); socket->deleteLater(); });
        socket->connectToHost(target, port);
    }
}

void WakeController::checkOnline()
{
    if (m_state != QLatin1String("waiting") || !m_folders || !m_folders->isVolumeOnline(m_volumeId))
        return;
    stop(QStringLiteral("awake"));
    emit finished(true, m_host);
}
