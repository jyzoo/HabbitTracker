#include "src/mainwindow.h"
#include "src/applogger.h"

#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("HabitTracker"));
    QApplication::setOrganizationName(QStringLiteral("HabitTracker"));
    AppLogger::install();
    app.setFont(QFont(QStringLiteral("Segoe UI"), 10));

    MainWindow window;
    window.show();
    return app.exec();
}
