#ifndef UDPSYNCMANAGER_H
#define UDPSYNCMANAGER_H

#include <QObject>
#include <QHostAddress>
#include <QSet>
#include <QJsonObject>

class QUdpSocket;

class UdpSyncManager : public QObject
{
    Q_OBJECT
public:
    explicit UdpSyncManager(QObject *parent = nullptr);
    bool isAvailable() const { return m_socket != nullptr; }
    void discover();
    bool sendChat(const QString &message);
signals:
    void peerFound(const QString &address);
    void chatReceived(const QString &address, const QString &message);
    void statusChanged(const QString &status);
private slots:
    void readPendingDatagrams();
private:
    bool sendMessage(const QHostAddress &address, quint16 port, const QJsonObject &message);
    QUdpSocket *m_socket = nullptr;
    QSet<QString> m_peers;
};

#endif
