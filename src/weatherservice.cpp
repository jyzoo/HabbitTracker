#include "weatherservice.h"

#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>

namespace {
QString weatherCachePath()
{
    const QString overrideDirectory = qEnvironmentVariable("HABITTRACKER_DATA_DIR").trimmed();
    const QString directory = overrideDirectory.isEmpty()
        ? QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
        : QDir(overrideDirectory).filePath(QStringLiteral("cache"));
    return QDir(directory).filePath(QStringLiteral("weather.json"));
}
}

WeatherService::WeatherService(QObject *parent) : QObject(parent), m_network(new QNetworkAccessManager(this)) {}

bool WeatherService::isCacheFresh(const QDateTime &savedAtUtc, const QDateTime &nowUtc)
{
    if (!savedAtUtc.isValid() || !nowUtc.isValid()) return false;
    const qint64 age = savedAtUtc.toUTC().secsTo(nowUtc.toUTC());
    return age >= 0 && age <= 3600;
}

void WeatherService::fetch(const QString &city)
{
    const QString name = city.trimmed();
    if (name.isEmpty() || name.size() > 80) { emit errorOccurred(QStringLiteral("Введите название города длиной до 80 символов.")); return; }
    if (m_reply) { m_reply->disconnect(this); m_reply->abort(); m_reply->deleteLater(); m_reply = nullptr; }
    QUrl url(QStringLiteral("https://geocoding-api.open-meteo.com/v1/search"));
    QUrlQuery query; query.addQueryItem(QStringLiteral("name"), name); query.addQueryItem(QStringLiteral("count"), QStringLiteral("1"));
    query.addQueryItem(QStringLiteral("language"), QStringLiteral("ru")); query.addQueryItem(QStringLiteral("format"), QStringLiteral("json"));
    url.setQuery(query);
    QNetworkRequest request(url); request.setTransferTimeout(10000);
    m_reply = m_network->get(request);
    connect(m_reply, &QNetworkReply::finished, this, [this, name] {
        QNetworkReply *reply = m_reply; m_reply = nullptr;
        const QByteArray body = reply->readAll(); const auto error = reply->error(); const QString errorText = reply->errorString(); reply->deleteLater();
        if (error != QNetworkReply::NoError) { loadCache(name); emit errorOccurred(QStringLiteral("Погода недоступна: %1").arg(errorText)); return; }
        QJsonParseError parseError; const auto doc = QJsonDocument::fromJson(body, &parseError);
        if (parseError.error != QJsonParseError::NoError) { loadCache(name); emit errorOccurred(QStringLiteral("Сервис вернул некорректный JSON.")); return; }
        const QJsonArray results = doc.object().value(QStringLiteral("results")).toArray();
        if (results.isEmpty()) { loadCache(name); emit errorOccurred(QStringLiteral("Город не найден.")); return; }
        const QJsonObject place = results.first().toObject();
        requestForecast(place.value(QStringLiteral("name")).toString(name), place.value(QStringLiteral("latitude")).toDouble(), place.value(QStringLiteral("longitude")).toDouble());
    });
}

void WeatherService::requestForecast(const QString &city, double latitude, double longitude)
{
    QUrl url(QStringLiteral("https://api.open-meteo.com/v1/forecast")); QUrlQuery query;
    query.addQueryItem(QStringLiteral("latitude"), QString::number(latitude, 'f', 4));
    query.addQueryItem(QStringLiteral("longitude"), QString::number(longitude, 'f', 4));
    query.addQueryItem(QStringLiteral("current"), QStringLiteral("temperature_2m,relative_humidity_2m,weather_code"));
    query.addQueryItem(QStringLiteral("timezone"), QStringLiteral("auto")); url.setQuery(query);
    QNetworkRequest request(url); request.setTransferTimeout(10000); m_reply = m_network->get(request);
    connect(m_reply, &QNetworkReply::finished, this, [this, city] {
        QNetworkReply *reply = m_reply; m_reply = nullptr; const QByteArray body = reply->readAll();
        const auto error = reply->error(); const QString text = reply->errorString(); reply->deleteLater();
        if (error != QNetworkReply::NoError) { loadCache(city); emit errorOccurred(QStringLiteral("Не удалось получить прогноз: %1").arg(text)); return; }
        const auto doc = QJsonDocument::fromJson(body); const QJsonObject current = doc.object().value(QStringLiteral("current")).toObject();
        if (current.isEmpty() || !current.value(QStringLiteral("temperature_2m")).isDouble()) { loadCache(city); emit errorOccurred(QStringLiteral("Ответ сервиса не содержит текущую погоду.")); return; }
        const int code = current.value(QStringLiteral("weather_code")).toInt(-1);
        const QString description = code == 0 ? QStringLiteral("Ясно") : code <= 3 ? QStringLiteral("Облачно") : code <= 67 ? QStringLiteral("Осадки") : QStringLiteral("Погодные условия: %1").arg(code);
        QJsonObject data{{QStringLiteral("temperature"), current.value(QStringLiteral("temperature_2m"))},
                         {QStringLiteral("humidity"), current.value(QStringLiteral("relative_humidity_2m"))},
                         {QStringLiteral("description"), description},
                         {QStringLiteral("savedAt"), QDateTime::currentDateTimeUtc().toSecsSinceEpoch()}};
        saveCache(city, data);
        emit weatherReady(city, data.value(QStringLiteral("temperature")).toDouble(), data.value(QStringLiteral("humidity")).toInt(), description, false);
    });
}

void WeatherService::loadCache(const QString &city)
{
    const QString path = weatherCachePath();
    QFile file(path); if (!file.open(QIODevice::ReadOnly)) return;
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    if (root.value(QStringLiteral("city")).toString().compare(city, Qt::CaseInsensitive) != 0) return;
    const QJsonObject data = root.value(QStringLiteral("weather")).toObject();
    if (!data.value(QStringLiteral("savedAt")).isDouble()
        || !isCacheFresh(QDateTime::fromSecsSinceEpoch(data.value(QStringLiteral("savedAt")).toInteger(), QTimeZone::UTC), QDateTime::currentDateTimeUtc())) return;
    emit weatherReady(city, data.value(QStringLiteral("temperature")).toDouble(), data.value(QStringLiteral("humidity")).toInt(), data.value(QStringLiteral("description")).toString(), true);
}

void WeatherService::saveCache(const QString &city, const QJsonObject &weather)
{
    const QString path = weatherCachePath();
    QDir().mkpath(QFileInfo(path).absolutePath()); QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly)) { file.write(QJsonDocument(QJsonObject{{QStringLiteral("city"), city}, {QStringLiteral("weather"), weather}}).toJson()); file.commit(); }
}
