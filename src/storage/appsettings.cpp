#include "appsettings.h"

#include <QSettings>

AppPreferences AppSettings::load(QSettings &settings)
{
    settings.beginGroup(QStringLiteral("preferences"));
    AppPreferences result;
    const QTime time = settings.value(QStringLiteral("reminderTime"), result.reminderTime).toTime();
    if (time.isValid()) result.reminderTime = time;
    result.reminderEnabled = settings.value(QStringLiteral("reminderEnabled"), false).toBool();
    const QString city = settings.value(QStringLiteral("weatherCity"), result.weatherCity).toString().trimmed();
    if (!city.isEmpty() && city.size() <= PreferenceLimits::MAX_CITY_NAME_LENGTH)
        result.weatherCity = city;
    settings.endGroup();
    return result;
}

void AppSettings::save(QSettings &settings, const AppPreferences &preferences)
{
    settings.beginGroup(QStringLiteral("preferences"));
    settings.setValue(QStringLiteral("reminderTime"), preferences.reminderTime.isValid()
        ? preferences.reminderTime
        : QTime(PreferenceLimits::DEFAULT_REMINDER_HOUR,
               PreferenceLimits::DEFAULT_REMINDER_MINUTE));
    settings.setValue(QStringLiteral("reminderEnabled"), preferences.reminderEnabled);
    const QString city = preferences.weatherCity.trimmed();
    if (!city.isEmpty() && city.size() <= PreferenceLimits::MAX_CITY_NAME_LENGTH)
        settings.setValue(QStringLiteral("weatherCity"), city);
    settings.endGroup();
}
