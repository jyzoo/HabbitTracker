QT += widgets sql network xml
CONFIG += c++17
CONFIG -= app_bundle
TEMPLATE = app
TARGET = HabitTracker
INCLUDEPATH += src src/core src/models src/widgets src/windows src/storage src/network src/api

SOURCES += \
    main.cpp \
    src/core/habit.cpp \
    src/core/remindercontroller.cpp \
    src/models/habitmodel.cpp \
    src/widgets/habitdialog.cpp \
    src/widgets/habitdelegate.cpp \
    src/widgets/activityspinner.cpp \
    src/widgets/statisticswidget.cpp \
    src/widgets/digitfilter.cpp \
    src/widgets/activityanalysiswidget.cpp \
    src/widgets/filemanagerpage.cpp \
    src/windows/mainwindow.cpp \
    src/storage/fileparser.cpp \
    src/storage/applogger.cpp \
    src/storage/appsettings.cpp \
    src/network/udpsyncmanager.cpp \
    src/api/weatherservice.cpp

HEADERS += \
    src/core/habit.h \
    src/core/preferences.h \
    src/core/remindercontroller.h \
    src/models/habitmodel.h \
    src/widgets/habitdialog.h \
    src/widgets/habitdelegate.h \
    src/widgets/activityspinner.h \
    src/widgets/statisticswidget.h \
    src/widgets/digitfilter.h \
    src/widgets/activityanalysiswidget.h \
    src/widgets/filemanagerpage.h \
    src/widgets/widgets.h \
    src/windows/mainwindow.h \
    src/storage/fileparser.h \
    src/storage/applogger.h \
    src/storage/appsettings.h \
    src/network/udpsyncmanager.h \
    src/api/weatherservice.h

RESOURCES += resources/resources.qrc

CONFIG += console
