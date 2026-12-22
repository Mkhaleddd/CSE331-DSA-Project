cmake_minimum_required(VERSION 3.16)
project(xml_editor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_CLI "Build the command-line xml_editor executable" ON)
option(BUILD_GUI "Build the Qt Widgets xml_editor_gui executable" ON)

set(CORE_SOURCES
    src/xml/xml_checker.cpp
    src/xml/xml_to_json.cpp
    src/network/graph.cpp
    src/network/relations.cpp
    src/network/suggestions.cpp
)

if(BUILD_CLI AND UNIX)
    add_executable(xml_editor
        src/main.cpp
        src/cli/parser.cpp
        src/cli/dispatcher.cpp
        src/cli/handlers.cpp
        src/cli/file_io.cpp
        src/network/graph_visualizer.cpp
        ${CORE_SOURCES}
    )
    target_include_directories(xml_editor PRIVATE src)
endif()

if(BUILD_GUI)
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTOUIC ON)
    set(CMAKE_AUTORCC ON)

    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

    add_executable(xml_editor_gui WIN32
        src/gui/gui_main.cpp
        src/gui/main_window.cpp
        src/gui/main_window.h
        src/gui/graph_widget.cpp
        src/gui/graph_widget.h
        src/gui/xml_helpers.cpp
        src/gui/xml_helpers.h
        ${CORE_SOURCES}
    )
    target_include_directories(xml_editor_gui PRIVATE src)
    target_link_libraries(xml_editor_gui PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
endif()
