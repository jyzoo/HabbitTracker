#ifndef APPSETTINGS_H
#define APPSETTINGS_H

#include <QTime>
#include <QString>
#include "preferences.h"

class QSettings;

// Содержит сохраняемые пользовательские настройки приложения.
struct AppPreferences
{
    QTime reminderTime = QTime(PreferenceLimits::DEFAULT_REMINDER_HOUR,
                               PreferenceLimits::DEFAULT_REMINDER_MINUTE);
    bool reminderEnabled = false;
    QString weatherCity = QStringLiteral("Москва");
};

namespace AppSettings {
// Загружает настройки из переданного объекта QSettings с проверкой значений.
AppPreferences load(QSettings &settings);
// Проверяет и сохраняет настройки напоминания и города.
void save(QSettings &settings, const AppPreferences &preferences);
}

#endif
