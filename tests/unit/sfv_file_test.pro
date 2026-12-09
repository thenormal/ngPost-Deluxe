# unit test of SfvFile (SFV check file: format, reading, CRC32 of a file): built and run by tests/run_tests.py
QT       += core
QT       -= gui
CONFIG   += console c++11
CONFIG   -= app_bundle
TARGET    = sfv_file_test
TEMPLATE  = app
INCLUDEPATH += ../../src/utils
include(../../src/3rdparty/rapidyenc/rapidyenc.pri)
SOURCES  += sfv_file_test.cpp ../../src/utils/SfvFile.cpp ../../src/utils/Yenc.cpp
HEADERS  += ../../src/utils/SfvFile.h ../../src/utils/Yenc.h
