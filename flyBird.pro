#-------------------------------------------------
#
# Project created by QtCreator 2024-09-20T10:08:02
#
#-------------------------------------------------

QT       += core gui multimedia

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = flyBird
VERSION = 1.3.0
TEMPLATE = app

# The following define makes your compiler emit warnings if you use
# any feature of Qt which has been marked as deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if you use deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

CONFIG += c++11

SOURCES += \
        audio.cpp \
        main.cpp \
        bird.cpp \
        difficulty.cpp \
    game.cpp \
    pipe.cpp \
    scoreboard.cpp

HEADERS += \
    audio.h \
    difficulty.h \
    game.h \
    pipe.h \
    bird.h \
    scoreboard.h

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    qrc.qrc

DISTFILES += \
    assets/audio/flap.wav \
    assets/audio/hit.wav \
    assets/audio/new_record.wav \
    assets/audio/score.wav \
    assets/images/background-day.png \
    assets/images/bluebird-downflap.png \
    assets/images/bluebird-midflap.png \
    assets/images/bluebird-upflap.png \
    assets/images/gameover.png \
    assets/images/invincibility-shield.png \
    assets/images/invincibility-star.png \
    assets/images/pipe-green.png
