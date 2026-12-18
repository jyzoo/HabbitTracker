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
    src/core/habit.cpp src/core/habit.h
    src/core/preferences.h
    src/core/remindercontroller.cpp src/core/remindercontroller.h
    src/models/habitmodel.cpp src/models/habitmodel.h
    src/widgets/habitdialog.cpp src/widgets/habitdialog.h
    src/widgets/habitdelegate.cpp src/widgets/habitdelegate.h
    src/widgets/activityspinner.cpp src/widgets/activityspinner.h
    src/widgets/statisticswidget.cpp src/widgets/statisticswidget.h
    src/widgets/digitfilter.cpp src/widgets/digitfilter.h
    src/widgets/activityanalysiswidget.cpp src/widgets/activityanalysiswidget.h
    src/widgets/filemanagerpage.cpp src/widgets/filemanagerpage.h
    src/widgets/widgets.h
    src/windows/mainwindow.cpp src/windows/mainwindow.h
    src/storage/fileparser.cpp src/storage/fileparser.h
    src/storage/applogger.cpp src/storage/applogger.h
    src/storage/appsettings.cpp src/storage/appsettings.h
    src/network/udpsyncmanager.cpp src/network/udpsyncmanager.h
    src/api/weatherservice.cpp src/api/weatherservice.h
    resources/resources.qrc
)

target_link_libraries(HabitTracker PRIVATE
    Qt6::Widgets Qt6::Sql Qt6::Network Qt6::Xml
)
target_include_directories(HabitTracker PRIVATE
    src src/core src/models src/widgets src/windows src/storage src/network src/api
)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Test)
    qt_add_executable(tst_habittracker
        tests/tst_habittracker.cpp
        src/core/habit.cpp src/core/habit.h
        src/core/preferences.h
        src/models/habitmodel.cpp src/models/habitmodel.h
        src/storage/appsettings.cpp src/storage/appsettings.h
        src/api/weatherservice.cpp src/api/weatherservice.h
    )
    target_link_libraries(tst_habittracker PRIVATE Qt6::Test Qt6::Gui Qt6::Sql Qt6::Network Qt6::Xml)
    target_include_directories(tst_habittracker PRIVATE
        src src/core src/models src/widgets src/windows src/storage src/network src/api
    )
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
