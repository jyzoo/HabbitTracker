QT += widgets concurrent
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
    src/statisticswidget.cpp \
    src/digitfilter.cpp \
    src/eventfilterpage.cpp \
    src/animationpage.cpp \
    src/fileparser.cpp \
    src/parserpage.cpp \
    src/filemanagerpage.cpp \
    src/mainwindow.cpp

HEADERS += \
    src/habit.h \
    src/habitdialog.h \
    src/habitmodel.h \
    src/habitdelegate.h \
    src/remindercontroller.h \
    src/mainwindow.h \
    src/widgets.h \
    src/statisticswidget.h \
    src/digitfilter.h \
    src/eventfilterpage.h \
    src/animationpage.h \
    src/fileparser.h \
    src/parserpage.h \
    src/filemanagerpage.h

win32:CONFIG += console
else:CONFIG += console
