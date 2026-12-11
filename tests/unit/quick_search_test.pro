# unit test of the quick search (Ctrl+K): all the matches are reachable, the cut is said: built and run by tests/run_tests.py
QT       += core gui widgets
CONFIG   += console c++11
CONFIG   -= app_bundle
TARGET    = quick_search_test
TEMPLATE  = app
INCLUDEPATH += ../../src/hmi
SOURCES  += quick_search_test.cpp ../../src/hmi/QuickSearchDialog.cpp
HEADERS  += ../../src/hmi/QuickSearchDialog.h
