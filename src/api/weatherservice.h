#ifndef WEATHERSERVICE_H
#define WEATHERSERVICE_H

#include <QObject>
#include <QJsonObject>
#include <QDateTime>

class QNetworkAccessManager;
class QNetworkReply;

// Получает текущую погоду через Open-Meteo и использует свежий локальный кэш.
class WeatherService : public QObject
{
    Q_OBJECT
public:
    explicit WeatherService(QObject *parent = nullptr);
    // Проверяет, что кэш не старше одного часа и не датирован будущим.
    static bool isCacheFresh(const QDateTime &savedAtUtc, const QDateTime &nowUtc);
    // Находит координаты города и запрашивает текущие погодные данные.
    void fetch(const QString &city);
signals:
    void weatherReady(const QString &city, double temperature, int humidity,
                      const QString &description, bool stale);
    void errorOccurred(const QString &message);
private:
    void requestForecast(const QString &city, double latitude, double longitude);
    void loadCache(const QString &city);
    void saveCache(const QString &city, const QJsonObject &weather);
    QNetworkAccessManager *m_network = nullptr;
    QNetworkReply *m_reply = nullptr;
};

#endif
