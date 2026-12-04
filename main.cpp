#include "src/mainwindow.h"

#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("HabitTracker"));
    QApplication::setOrganizationName(QStringLiteral("HabitTracker"));
    app.setFont(QFont(QStringLiteral("Segoe UI"), 10));

    MainWindow window;
    window.show();
    return app.exec();
}
