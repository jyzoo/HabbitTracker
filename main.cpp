#include "windows/mainwindow.h"
#include "storage/applogger.h"

#include <QApplication>
#include <QDir>
#include <QFont>
#include <QSettings>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("HabitTracker"));
    QApplication::setOrganizationName(QStringLiteral("HabitTracker"));
    const QString dataOverride = qEnvironmentVariable("HABITTRACKER_DATA_DIR").trimmed();
    if (!dataOverride.isEmpty()) {
        const QString dataDirectory = QDir(dataOverride).absolutePath();
        QDir().mkpath(dataDirectory);
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dataDirectory);
    }
    AppLogger::install();
    app.setFont(QFont(QStringLiteral("Segoe UI"), 10));

    MainWindow window;
    window.show();
    return app.exec();
}
