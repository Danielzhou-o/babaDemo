QT += core gui widgets

CONFIG += c++17
TEMPLATE = app
TARGET = BabaDemo

SOURCES += \
    main.cpp \
    widget.cpp \
    boardwidget.cpp \
    game.cpp \
    levelrepository.cpp \
    levelselectwidget.cpp \
    editorcanvas.cpp \
    leveleditorwidget.cpp \
    entitypainter.cpp

HEADERS += \
    widget.h \
    boardwidget.h \
    game.h \
    levelrepository.h \
    levelselectwidget.h \
    editorcanvas.h \
    leveleditorwidget.h \
    entitypainter.h

FORMS += \
    widget.ui

msvc: QMAKE_CXXFLAGS += /utf-8
