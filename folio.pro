QT += core gui qml quick quickcontrols2 dbus network

CONFIG += c++17 release
TARGET = folio
TEMPLATE = app

HEADERS += \
    src/backend.h \
    src/booklet.h \
    src/cli.h \
    src/sheetitem.h \
    src/theme.h \
    src/translator.h

SOURCES += \
    src/main.cpp \
    src/backend.cpp \
    src/booklet.cpp \
    src/cli.cpp \
    src/sheetitem.cpp \
    src/theme.cpp \
    src/translator.cpp

RESOURCES += src/resources.qrc
