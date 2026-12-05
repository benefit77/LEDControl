QT += core gui widgets serialport

CONFIG += c++17
TEMPLATE = app
TARGET = LEDControl

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    channelwidget.cpp \
    modedialog.cpp \
    serialcontroller.cpp \
    protocol.cpp

HEADERS += \
    mainwindow.h \
    channelwidget.h \
    modedialog.h \
    serialcontroller.h \
    protocol.h

RESOURCES += resources.qrc

unix:!macx {
    QMAKE_CXXFLAGS += -Wall -Wextra
}
