QT       += core gui multimedia

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

TARGET = flyBird
TEMPLATE = app
VERSION = 2.0.0

DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += \
    main.cpp \
    world_tour.cpp \
    difficulty.cpp \
    scoreboard.cpp \
    audio.cpp \
    bird.cpp \
    pipe.cpp \
    game.cpp

HEADERS += \
    world_tour.h \
    difficulty.h \
    scoreboard.h \
    audio.h \
    bird.h \
    pipe.h \
    game.h

RESOURCES += \
    qrc.qrc

qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
