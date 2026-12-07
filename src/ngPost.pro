CONFIG  += use_hmi

use_hmi {
    QT += gui
    greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

    DEFINES += __USE_HMI__
}
else {
    QT -= gui
    CONFIG += console
}

include(ngPost.pri)

use_hmi {
SOURCES += \
    hmi/AboutNgPost.cpp \
    hmi/AutoPostWidget.cpp \
    hmi/CheckBoxCenterWidget.cpp \
    hmi/FeedbackDialog.cpp \
    hmi/GroupsEdit.cpp \
    hmi/GuidedPostWidget.cpp \
    hmi/HelpWidget.cpp \
    hmi/NfoCard.cpp \
    hmi/NfoPreviewDialog.cpp \
    hmi/PostCheckDialog.cpp \
    hmi/DuplicatesDialog.cpp \
    hmi/ProfileBar.cpp \
    hmi/PostTargetsBox.cpp \
    hmi/PostingWidget.cpp \
    hmi/SignedListWidget.cpp \
    hmi/ServersWidget.cpp \
    hmi/HistoryWidget.cpp \
    hmi/NzbCheckDialog.cpp \
    hmi/SpeedTestDialog.cpp \
    hmi/HomeWidget.cpp \
    hmi/QuickSearchDialog.cpp \
    hmi/IndexersWidget.cpp \
    hmi/DownloadersWidget.cpp \
    hmi/AfterPostWidget.cpp \
    hmi/NzbToolsWidget.cpp \
    utils/NzbEditor.cpp \
    utils/GroupSearch.cpp \
    hmi/SearchWidget.cpp \
    hmi/PostsWidget.cpp \
    hmi/StatsWidget.cpp \
    hmi/MainWindow.cpp

HEADERS += \
    hmi/AboutNgPost.h \
    hmi/AutoPostWidget.h \
    hmi/CheckBoxCenterWidget.h \
    hmi/FeedbackDialog.h \
    hmi/GroupsEdit.h \
    hmi/GuidedPostWidget.h \
    hmi/NfoCard.h \
    hmi/NfoPreviewDialog.h \
    hmi/PostCheckDialog.h \
    hmi/DuplicatesDialog.h \
    hmi/ProfileBar.h \
    hmi/PostTargetsBox.h \
    hmi/HelpWidget.h \
    hmi/PostingWidget.h \
    hmi/SignedListWidget.h \
    hmi/ServersWidget.h \
    hmi/HistoryWidget.h \
    hmi/NzbCheckDialog.h \
    hmi/SpeedTestDialog.h \
    hmi/HomeWidget.h \
    hmi/QuickSearchDialog.h \
    hmi/IndexersWidget.h \
    hmi/DownloadersWidget.h \
    hmi/AfterPostWidget.h \
    hmi/NzbToolsWidget.h \
    utils/NzbEditor.h \
    utils/GroupSearch.h \
    hmi/SearchWidget.h \
    hmi/PostsWidget.h \
    hmi/StatsWidget.h \
    hmi/MainWindow.h

FORMS += \
    hmi/AboutNgPost.ui \
    hmi/AutoPostWidget.ui \
    hmi/MainWindow.ui \
    hmi/PostingWidget.ui
}
