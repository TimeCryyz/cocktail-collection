QT       += core gui widgets sql network

CONFIG += c++17 console
CONFIG -= app_bundle

DEFINES += QT_MESSAGELOGCONTEXT

CODECFORTR = UTF-8
QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8

SOURCES += \
    src/addcocktaildialog.cpp \
    src/cocktaildelegate.cpp \
    src/cocktailshare.cpp \
    src/digitfilter.cpp \
    src/hotkeyfilter.cpp \
    src/logger.cpp \
    src/main.cpp \
    src/mainwindow.cpp \
    src/notificationwidget.cpp \
    src/platformservices.cpp \
    src/shareprotocol.cpp \
    src/spinnerwidget.cpp \
    src/strengthchartwidget.cpp \
    src/weatherclient.cpp \
    src/weatherdata.cpp \
    models/cocktailimportworker.cpp \
    models/cocktailio.cpp \
    models/cocktailmodel.cpp \
    models/cocktailrepository.cpp

HEADERS += \
    src/addcocktaildialog.h \
    src/cocktaildelegate.h \
    src/cocktailshare.h \
    src/digitfilter.h \
    src/hotkeyfilter.h \
    src/logger.h \
    src/mainwindow.h \
    src/notificationwidget.h \
    src/platformservices.h \
    src/shareprotocol.h \
    src/spinnerwidget.h \
    src/strengthchartwidget.h \
    src/weatherclient.h \
    src/weatherdata.h \
    models/cocktailimportworker.h \
    models/cocktailio.h \
    models/cocktailmodel.h \
    models/cocktailrepository.h

msvc: QMAKE_CXXFLAGS += /utf-8
