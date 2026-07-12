#-------------------------------------------------
#
# Project created by QtCreator 2014-12-06T16:32:22
#
#-------------------------------------------------

QT       += core opengl

QT       -= gui

TARGET = CityDomainPreprocessor
CONFIG   += console
CONFIG   -= app_bundle

TEMPLATE = app

LIBS += -lGL -lGLU -lglut -lpng

SOURCES += main.cpp \
    render.cpp \
    file_io.cpp \
    globals.cpp \
    domain_mesh.cpp

HEADERS += \
    render.h \
    file_io.h \
    globals.h \
    domain_mesh.h
