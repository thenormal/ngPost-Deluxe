# unit test of Yenc (yEnc encoding and CRC32 with rapidyenc): built and run by tests/run_tests.py
QT       += core
QT       -= gui
CONFIG   += console c++11
CONFIG   -= app_bundle
TARGET    = yenc_test
TEMPLATE  = app
INCLUDEPATH += ../../src/utils
include(../../src/3rdparty/rapidyenc/rapidyenc.pri)
SOURCES  += yenc_test.cpp ../../src/utils/Yenc.cpp
HEADERS  += ../../src/utils/Yenc.h
