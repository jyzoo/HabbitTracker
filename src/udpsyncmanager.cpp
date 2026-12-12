#include "udpsyncmanager.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkDatagram>
#include <QNetworkInterface>
#include <QSysInfo>
#include <QTimer>
#include <QUdpSocket>

namespace { constexpr quint16 kPort = 45454; }

UdpSyncManager::UdpSyncManager(QObject *parent) : QObject(parent), m_socket(new QUdpSocket(this))
{
    if (!m_socket->bind(QHostAddress::AnyIPv4, kPort,
                        QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
        emit statusChanged(QStringLiteral("UDP недоступен: %1").arg(m_socket->errorString()));
        m_socket->deleteLater(); m_socket = nullptr; return;
    }
    connect(m_socket, &QUdpSocket::readyRead, this, &UdpSyncManager::readPendingDatagrams);
}

void UdpSyncManager::discover()
{
    if (!m_socket) { emit statusChanged(QStringLiteral("Сокет UDP не открыт.")); return; }
    m_peers.clear();
    sendMessage(QHostAddress::Broadcast, kPort,
                {{QStringLiteral("type"), QStringLiteral("discovery")},
                 {QStringLiteral("device"), QSysInfo::machineHostName()}});
    emit statusChanged(QStringLiteral("Поиск устройств в локальной сети…"));
    QTimer::singleShot(2500, this, [this] {
        emit statusChanged(m_peers.isEmpty()
            ? QStringLiteral("Устройства не найдены. Проверьте сеть и правила firewall.")
            : QStringLiteral("Найдено устройств: %1").arg(m_peers.size()));
    });
}

bool UdpSyncManager::sendChat(const QString &message)
{
    if (!m_socket || message.trimmed().isEmpty() || message.size() > 500) return false;
    const QJsonObject packet{{QStringLiteral("type"), QStringLiteral("chat_message")},
                             {QStringLiteral("message"), message.trimmed()},
                             {QStringLiteral("timestamp"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate)}};
    bool sent = false;
    for (const QString &peer : m_peers)
        sent = sendMessage(QHostAddress(peer), kPort, packet) || sent;
    return sent;
}

bool UdpSyncManager::sendMessage(const QHostAddress &address, quint16 port, const QJsonObject &message)
{
    const QByteArray bytes = QJsonDocument(message).toJson(QJsonDocument::Compact);
    return m_socket && bytes.size() <= 1200 && m_socket->writeDatagram(bytes, address, port) == bytes.size();
}

void UdpSyncManager::readPendingDatagrams()
{
    while (m_socket && m_socket->hasPendingDatagrams()) {
        const QNetworkDatagram datagram = m_socket->receiveDatagram();
        if (datagram.data().size() > 1200) continue;
        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(datagram.data(), &error);
        if (error.error != QJsonParseError::NoError || !doc.isObject()) continue;
        const QJsonObject obj = doc.object();
        const QString type = obj.value(QStringLiteral("type")).toString();
        if (QNetworkInterface::allAddresses().contains(datagram.senderAddress())) continue;
        if (type == QStringLiteral("discovery")) {
            sendMessage(datagram.senderAddress(), kPort,
                        {{QStringLiteral("type"), QStringLiteral("discovery_response")},
                         {QStringLiteral("device"), QSysInfo::machineHostName()}});
        } else if (type == QStringLiteral("discovery_response")) {
            const QString address = datagram.senderAddress().toString();
            if (!m_peers.contains(address)) { m_peers.insert(address); emit peerFound(address); }
        } else if (type == QStringLiteral("chat_message")) {
            const QString message = obj.value(QStringLiteral("message")).toString();
            if (!message.isEmpty() && message.size() <= 500)
                emit chatReceived(datagram.senderAddress().toString(), message);
        }
    }
}
