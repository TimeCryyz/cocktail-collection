QT       += core gui widgets sql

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
    src/digitfilter.cpp \
    src/hotkeyfilter.cpp \
    src/spinnerwidget.cpp \
    src/notificationwidget.cpp \
    models/cocktailmodel.cpp \
    models/cocktailrepository.cpp \
    models/cocktailio.cpp \
    models/cocktailimportworker.cpp

HEADERS += \
    src/addcocktaildialog.h \
    src/cocktaildelegate.h \
    src/mainwindow.h \
    src/strengthchartwidget.h \
    src/digitfilter.h \
    src/hotkeyfilter.h \
    src/spinnerwidget.h \
    src/notificationwidget.h \
    models/cocktailmodel.h \
    models/cocktailrepository.h \
    models/cocktailio.h \
    models/cocktailimportworker.h

msvc: QMAKE_CXXFLAGS += /utf-8
