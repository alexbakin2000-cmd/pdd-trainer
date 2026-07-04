cmake_minimum_required(VERSION 3.15)
project(pdd_trainer)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Core Xml)

include_directories(src)

set(APP_ICON "${CMAKE_SOURCE_DIR}/icon.icns")
set_source_files_properties(${APP_ICON} PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")

add_executable(pdd_trainer MACOSX_BUNDLE
    src/main.cpp
    src/MainWindow.cpp
    src/DataLoader.cpp
    src/QuizManager.cpp
    src/StatisticsManager.cpp
    ${APP_ICON}
)

set_target_properties(pdd_trainer PROPERTIES
    MACOSX_BUNDLE_ICON_FILE icon.icns
    MACOSX_BUNDLE_BUNDLE_NAME "Тренажёр ПДД"
)

target_link_libraries(pdd_trainer Qt6::Widgets Qt6::Core Qt6::Xml)