cmake_minimum_required(VERSION 3.21)
project(HabitTracker VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets Sql Network Xml)

qt_add_executable(HabitTracker
    main.cpp
    src/habit.cpp src/habit.h
    src/habitdialog.cpp src/habitdialog.h
    src/habitmodel.cpp src/habitmodel.h
    src/habitdelegate.cpp src/habitdelegate.h
    src/remindercontroller.cpp src/remindercontroller.h
    src/activityspinner.cpp src/activityspinner.h
    src/statisticswidget.cpp src/statisticswidget.h
    src/digitfilter.cpp src/digitfilter.h
    src/fileparser.cpp src/fileparser.h
    src/activityanalysiswidget.cpp src/activityanalysiswidget.h
    src/filemanagerpage.cpp src/filemanagerpage.h
    src/mainwindow.cpp src/mainwindow.h
    src/udpsyncmanager.cpp src/udpsyncmanager.h
    src/weatherservice.cpp src/weatherservice.h
    src/applogger.cpp src/applogger.h
    src/appsettings.cpp src/appsettings.h
    src/widgets.h
)

target_link_libraries(HabitTracker PRIVATE
    Qt6::Widgets Qt6::Sql Qt6::Network Qt6::Xml
)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Test)
    qt_add_executable(tst_habittracker
        tests/tst_habittracker.cpp
        src/habit.cpp src/habit.h
        src/habitmodel.cpp src/habitmodel.h
        src/appsettings.cpp src/appsettings.h
        src/weatherservice.cpp src/weatherservice.h
    )
    target_link_libraries(tst_habittracker PRIVATE Qt6::Test Qt6::Gui Qt6::Sql Qt6::Network Qt6::Xml)
    target_include_directories(tst_habittracker PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    add_test(NAME habittracker-unit COMMAND tst_habittracker)
    get_filename_component(QT_INSTALL_PREFIX "${Qt6_DIR}/../../.." ABSOLUTE)
    get_filename_component(CXX_COMPILER_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
    set_tests_properties(habittracker-unit PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${QT_INSTALL_PREFIX}/plugins;PATH=${QT_INSTALL_PREFIX}/bin\\;${CXX_COMPILER_DIR}\\;$ENV{PATH}")
endif()

if(WIN32)
    target_compile_definitions(HabitTracker PRIVATE NOMINMAX)
endif()

include(GNUInstallDirs)
install(TARGETS HabitTracker RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
