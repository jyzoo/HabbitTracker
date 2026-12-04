QT += widgets
CONFIG += c++17
CONFIG -= app_bundle
TEMPLATE = app
TARGET = HabitTracker

SOURCES += \
    main.cpp \
    src/habit.cpp \
    src/habitcard.cpp \
    src/habitdialog.cpp \
    src/mainwindow.cpp

HEADERS += \
    src/habit.h \
    src/habitcard.h \
    src/habitdialog.h \
    src/mainwindow.h \
    src/widgets.h

win32:CONFIG += console
else:CONFIG += console
