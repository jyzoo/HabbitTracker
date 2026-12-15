QT += widgets sql network xml
CONFIG += c++17
CONFIG -= app_bundle
TEMPLATE = app
TARGET = HabitTracker

SOURCES += \
    main.cpp \
    src/habit.cpp \
    src/habitdialog.cpp \
    src/habitmodel.cpp \
    src/habitdelegate.cpp \
    src/remindercontroller.cpp \
    src/activityspinner.cpp \
    src/statisticswidget.cpp \
    src/digitfilter.cpp \
    src/fileparser.cpp \
    src/activityanalysiswidget.cpp \
    src/filemanagerpage.cpp \
    src/mainwindow.cpp \
    src/udpsyncmanager.cpp \
    src/weatherservice.cpp \
    src/applogger.cpp \
    src/appsettings.cpp

HEADERS += \
    src/habit.h \
    src/habitdialog.h \
    src/habitmodel.h \
    src/habitdelegate.h \
    src/remindercontroller.h \
    src/activityspinner.h \
    src/mainwindow.h \
    src/widgets.h \
    src/statisticswidget.h \
    src/digitfilter.h \
    src/fileparser.h \
    src/activityanalysiswidget.h \
    src/filemanagerpage.h \
    src/udpsyncmanager.h \
    src/weatherservice.h \
    src/applogger.h \
    src/appsettings.h

CONFIG += console
