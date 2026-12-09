# unit test of PostPreview (what a post will be: volumes, par2, Articles, space, time): built and run by tests/run_tests.py
QT       += core
QT       -= gui
CONFIG   += console c++11
CONFIG   -= app_bundle
TARGET    = post_preview_test
TEMPLATE  = app
INCLUDEPATH += ../../src/utils
SOURCES  += post_preview_test.cpp ../../src/utils/PostPreview.cpp ../../src/utils/PostChecker.cpp ../../src/utils/NfoWriter.cpp
HEADERS  += ../../src/utils/PostPreview.h ../../src/utils/PostChecker.h ../../src/utils/NfoWriter.h
