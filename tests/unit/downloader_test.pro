# unit test of the download programs (SABnzbd, NZBGet): requests, answers read, and fake programs on this computer (no GUI)
QT       += core network
QT       -= gui
CONFIG   += console c++11
CONFIG   -= app_bundle
TARGET    = downloader_test
TEMPLATE  = app
INCLUDEPATH += ../../src/utils
SOURCES  += downloader_test.cpp ../../src/utils/Downloader.cpp
HEADERS  += ../../src/utils/Downloader.h
