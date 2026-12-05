QT += core
QT -= gui

CONFIG += console c++17
CONFIG -= app_bundle
TEMPLATE = app
TARGET = protocol_test

INCLUDEPATH += ..

SOURCES += \
    protocol_test.cpp \
    ../protocol.cpp

HEADERS += \
    ../protocol.h
