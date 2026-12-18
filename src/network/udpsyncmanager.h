#ifndef UDPSYNCMANAGER_H
#define UDPSYNCMANAGER_H

#include <QObject>
#include <QHostAddress>
#include <QSet>
#include <QJsonObject>

class QUdpSocket;

// Ищет экземпляры HabitTracker в локальной сети и передаёт короткие сообщения по UDP.
class UdpSyncManager : public QObject
{
    Q_OBJECT
public:
    explicit UdpSyncManager(QObject *parent = nullptr);
    bool isAvailable() const { return m_socket != nullptr; }
    // Ищет другие экземпляры приложения в локальной сети.
    void discover();
    // Отправляет текстовое сообщение всем найденным участникам.
    bool sendChat(const QString &message);
signals:
    void peerFound(const QString &address);
    void chatReceived(const QString &address, const QString &message);
    void statusChanged(const QString &status);
private slots:
    // Читает датаграммы UDP и обрабатывает обнаружение или входящее сообщение.
    void readPendingDatagrams();
private:
    // Сериализует и отправляет ограниченное по размеру сообщение JSON.
    bool sendMessage(const QHostAddress &address, quint16 port, const QJsonObject &message);
    QUdpSocket *m_socket = nullptr;
    QSet<QString> m_peers;
};

#endif
