QT       += core gui widgets serialport charts

CONFIG += c++11

TARGET = ThermocoupleDataLogger
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    thermocouplereader.cpp \
    datalogger.cpp \
    temperaturechart.cpp \
    temperaturestatistics.cpp \
    temperaturealarm.cpp

HEADERS += \
    mainwindow.h \
    thermocouplereader.h \
    datalogger.h \
    temperaturechart.h \
    temperaturestatistics.h \
    temperaturealarm.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
