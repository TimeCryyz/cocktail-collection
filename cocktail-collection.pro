QT       += core gui widgets

CONFIG += c++17 console
CONFIG -= app_bundle

CODECFORTR = UTF-8
QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8

SOURCES += \
    src/addcocktaildialog.cpp \
    src/cocktaildelegate.cpp \
    src/main.cpp \
    src/mainwindow.cpp \
    src/strengthchartwidget.cpp \
    models/cocktailmodel.cpp

HEADERS += \
    src/addcocktaildialog.h \
    src/cocktaildelegate.h \
    src/mainwindow.h \
    src/strengthchartwidget.h \
    models/cocktailmodel.h