QT += core

CONFIG += c++17 console
CONFIG -= app_bundle
TEMPLATE = app
TARGET = BabaDemoCore

SOURCES += \
    main.cpp \
    game.cpp \
    levelrepository.cpp

HEADERS += \
    game.h \
    levelrepository.h

msvc: QMAKE_CXXFLAGS += /utf-8

