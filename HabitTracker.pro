QT += widgets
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
    src/mainwindow.cpp

HEADERS += \
    src/habit.h \
    src/habitdialog.h \
    src/habitmodel.h \
    src/habitdelegate.h \
    src/remindercontroller.h \
    src/mainwindow.h \
    src/widgets.h

win32:CONFIG += console
else:CONFIG += console
