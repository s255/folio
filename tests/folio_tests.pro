QT += core gui network testlib
CONFIG += c++17 testcase
TARGET = folio_tests
TEMPLATE = app

INCLUDEPATH += ../src
RESOURCES += ../src/resources.qrc

HEADERS += ../src/backend.h ../src/booklet.h ../src/theme.h ../src/translator.h
SOURCES += folio_tests.cpp ../src/backend.cpp ../src/booklet.cpp ../src/theme.cpp ../src/translator.cpp
