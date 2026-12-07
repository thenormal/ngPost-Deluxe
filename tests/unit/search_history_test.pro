# unit test of the history of the searches of the page Search (no GUI)
QT       += core
QT       -= gui
CONFIG   += console c++11
CONFIG   -= app_bundle
TARGET    = search_history_test
TEMPLATE  = app
INCLUDEPATH += ../../src/utils
SOURCES  += search_history_test.cpp ../../src/utils/SearchHistory.cpp
HEADERS  += ../../src/utils/SearchHistory.h
