# unit test of the search on the indexers (Newznab): answers read, addresses, and a fake indexer on this computer (no GUI)
QT       += core network
QT       -= gui
CONFIG   += console c++11
CONFIG   -= app_bundle
TARGET    = newznab_test
TEMPLATE  = app
INCLUDEPATH += ../../src/utils
SOURCES  += newznab_test.cpp ../../src/utils/Newznab.cpp
HEADERS  += ../../src/utils/Newznab.h
