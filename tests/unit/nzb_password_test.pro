# unit test of the password read in the head of an NZB (History of the old posts): built and run by tests/run_tests.py
QT       += core
QT       -= gui
CONFIG   += console c++11
CONFIG   -= app_bundle
TARGET    = nzb_password_test
TEMPLATE  = app
INCLUDEPATH += ../../src/utils
SOURCES  += nzb_password_test.cpp ../../src/utils/NzbPassword.cpp
HEADERS  += ../../src/utils/NzbPassword.h
