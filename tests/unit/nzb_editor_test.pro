# unit test of the NZB tools (read, merge, split, duplicates, title and password): no GUI
QT       += core
QT       -= gui
CONFIG   += console c++11
CONFIG   -= app_bundle
TARGET    = nzb_editor_test
TEMPLATE  = app
INCLUDEPATH += ../../src/utils
SOURCES  += nzb_editor_test.cpp ../../src/utils/NzbEditor.cpp
HEADERS  += ../../src/utils/NzbEditor.h
