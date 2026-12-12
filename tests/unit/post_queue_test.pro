# unit test of the queue of the posts (order, writes grouped in a batch): built and run by tests/run_tests.py
QT       += core
QT       -= gui
CONFIG   += console c++11
CONFIG   -= app_bundle
TARGET    = post_queue_test
TEMPLATE  = app
INCLUDEPATH += ../../src
SOURCES  += post_queue_test.cpp ../../src/PostQueue.cpp
HEADERS  += ../../src/PostQueue.h
