QT += core gui widgets

CONFIG += c++17
TARGET = xml_editor_gui
TEMPLATE = app

INCLUDEPATH += src

SOURCES += \
    src/gui/gui_main.cpp \
    src/gui/main_window.cpp \
    src/gui/graph_widget.cpp \
    src/gui/xml_helpers.cpp \
    src/xml/xml_checker.cpp \
    src/xml/xml_to_json.cpp \
    src/network/graph.cpp \
    src/network/relations.cpp \
    src/network/suggestions.cpp

HEADERS += \
    src/gui/main_window.h \
    src/gui/graph_widget.h \
    src/gui/xml_helpers.h \
    src/xml/xml_checker.h \
    src/xml/xml_to_json.h \
    src/network/graph.h \
    src/network/relations.h \
    src/network/suggestions.h
