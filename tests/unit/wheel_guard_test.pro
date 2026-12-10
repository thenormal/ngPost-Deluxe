# unit test of WheelGuard (the wheel over a number box that is not selected scrolls the page): built and run by tests/run_tests.py
QT       += core gui widgets
CONFIG   += console c++11
CONFIG   -= app_bundle
TARGET    = wheel_guard_test
TEMPLATE  = app
INCLUDEPATH += ../../src/hmi
SOURCES  += wheel_guard_test.cpp
HEADERS  += ../../src/hmi/WheelGuard.h
