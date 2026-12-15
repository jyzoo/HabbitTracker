#ifndef APPSETTINGS_H
#define APPSETTINGS_H

#include <QTime>
#include <QString>

class QSettings;

struct AppPreferences
{
    QTime reminderTime = QTime(20, 0);
    bool reminderEnabled = false;
    QString weatherCity = QStringLiteral("Москва");
};

namespace AppSettings {
AppPreferences load(QSettings &settings);
void save(QSettings &settings, const AppPreferences &preferences);
}

#endif
