# unit test of the search of newsgroups on a server (a small fake server on the local machine): no GUI
QT       += core network
QT       -= gui
CONFIG   += console c++11
CONFIG   -= app_bundle
TARGET    = group_search_test
TEMPLATE  = app
INCLUDEPATH += ../../src ../../src/utils
SOURCES  += group_search_test.cpp ../../src/utils/GroupSearch.cpp
HEADERS  += ../../src/utils/GroupSearch.h
