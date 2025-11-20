QT -= gui
QT += core

CONFIG += c++17 console
CONFIG -= app_bundle

TARGET = automaton
TEMPLATE = app

SOURCES += \
    main.cpp \
    Automaton.cpp

HEADERS += \
    Automaton.h
