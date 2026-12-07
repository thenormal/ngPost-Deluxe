# unit test of the saved searches of the page Search (new posts, file, checks with a fake indexer; no GUI)
QT       += core network
QT       -= gui
CONFIG   += console c++11
CONFIG   -= app_bundle
TARGET    = saved_searches_test
TEMPLATE  = app
INCLUDEPATH += ../../src/utils
SOURCES  += saved_searches_test.cpp ../../src/utils/Newznab.cpp ../../src/utils/SavedSearches.cpp
HEADERS  += ../../src/utils/Newznab.h ../../src/utils/SavedSearches.h
