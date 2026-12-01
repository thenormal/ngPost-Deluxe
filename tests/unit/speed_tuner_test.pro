# unit test of SpeedTuner (the advice of the speed test): built and run by tests/run_tests.py
QT       += core
QT       -= gui
CONFIG   += console c++11
CONFIG   -= app_bundle
TARGET    = speed_tuner_test
TEMPLATE  = app
INCLUDEPATH += ../../src/utils
SOURCES  += speed_tuner_test.cpp ../../src/utils/SpeedTuner.cpp
HEADERS  += ../../src/utils/SpeedTuner.h
