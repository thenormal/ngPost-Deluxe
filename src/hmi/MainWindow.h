//========================================================================
//
// Copyright (C) 2020 Matthieu Bruel <Matthieu.Bruel@gmail.com>
// This file is a part of ngPost : https://github.com/mbruel/ngPost
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, version 3..
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program. If not, see <http://www.gnu.org/licenses/>
//
//========================================================================

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "ProgressInfo.h"
#include <QFileInfoList>
#include <QMap>
#include "utils/PostChecker.h"
#include "utils/PostRequest.h"
class QSpinBox;
class QTimer;
class ServersWidget;
class IndexersWidget;
class DownloadersWidget;
class SearchWidget;
class NzbToolsWidget;
class NgPost;
struct NntpServerParams;
class NntpFile;
class PostingWidget;
class AutoPostWidget;
class QStackedWidget;
class QButtonGroup;
class QPushButton;
class QLabel;
class QComboBox;
class QGridLayout;
class QFrame;
class QLineEdit;
class QCheckBox;
class QDoubleSpinBox;
class QPlainTextEdit;
class QSystemTrayIcon;
class HistoryWidget;
class HomeWidget;
class QuickSearchDialog;
class PostsWidget;
class HelpWidget;
class GuidedPostWidget;
class GroupsEdit;

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

private:
    enum class STATE {IDLE, POSTING, STOPPING};

    Ui::MainWindow *_ui;
    NgPost         *_ngPost;
    STATE           _state;
    PostingWidget  *_quickJobTab;
    AutoPostWidget *_autoPostTab;
    ServersWidget  *_servers; //!< server section (list + details)
    IndexersWidget *_indexersBox = nullptr; //!< page Servers: the indexers of the page Search
    DownloadersWidget *_downloadersBox = nullptr; //!< page Servers: SABnzbd / NZBGet of the page Search
    NzbToolsWidget *_nzbTools = nullptr;    //!< page NZB tools
    SearchWidget   *_search = nullptr;      //!< page Search (indexers)

    // autosave: the settings are saved automatically shortly after each change made by the user
    QTimer         *_autoSaveTimer;
    bool            _autoSaveReady;     //!< false during the initialisation (the widgets are filled by the code)
    bool            _autoSaveQuickTab;  //!< a setting of the default Quick Post tab changed
    bool            _autoSaveAutoTab;   //!< a setting of the Auto Posting tab changed
    static constexpr int sAutoSaveDelayMs = 1000;

    // new layout of ngPost Deluxe: side bar + pages
    enum Page {PAGE_POSTS = 0, PAGE_SERVERS, PAGE_SETTINGS, PAGE_HISTORY, PAGE_HELP, PAGE_GUIDED, PAGE_LIST, PAGE_HOME, PAGE_SEARCH, PAGE_NZB}; //!< PAGE_POSTS: Quick Post and Auto Posting, PAGE_LIST: the page Posts
    enum Nav  {NAV_HOME = 0, NAV_GUIDED, NAV_QUICK, NAV_AUTO, NAV_LIST, NAV_SEARCH, NAV_NZB, NAV_SERVERS, NAV_SETTINGS, NAV_HISTORY, NAV_HELP, NB_NAV};
    QStackedWidget *_pages;
    QButtonGroup   *_nav;
    QPushButton    *_navButtons[NB_NAV];
    HistoryWidget  *_history;
    HomeWidget     *_home = nullptr;        //!< the page Home
    QLabel         *_postsBadge = nullptr;  //!< side bar: number of posts that are not finished, on the entry Posts
    QLabel         *_searchBadge = nullptr; //!< side bar: new posts of the saved searches, on the entry Search
    QCheckBox      *_homeStartCB = nullptr; //!< Settings, General: start on the Home
    HelpWidget     *_help;
    GuidedPostWidget *_guided = nullptr; //!< Guided Post wizard
    PostsWidget    *_posts = nullptr;  //!< page Posts: all the posts of the session
    QString         _jobName;     //!< post shown in the bottom bar (empty: none)
    bool            _pauseIcon;   //!< the pause button shows pause (true) or play
    QCheckBox      *_historyCB;
    QCheckBox      *_duplicatesCB;
    class AfterPostWidget *_afterPostBox = nullptr; //!< Settings > NZB files: after the post
    QCheckBox      *_searchHistoryCB = nullptr;           //!< the page Search suggests the last searches
    QPushButton    *_searchHistoryClearButton = nullptr;
    // verification of the posts (1.6)
    QCheckBox      *_verifyCB       = nullptr;
    QLabel         *_verifyWaitLbl  = nullptr;
    QSpinBox       *_verifyWaitSB   = nullptr;
    QLabel         *_verifyTriesLbl = nullptr;
    QSpinBox       *_verifyTriesSB  = nullptr;
    QCheckBox      *_verifyRepostCB = nullptr;
    QCheckBox      *_genSfvCB = nullptr;    //!< add an SFV check file to the post
    QLabel         *_verifyHint     = nullptr;
    QLabel         *_posterHint     = nullptr; //!< why the Poster can't be changed (obfuscation, new one for each post)
    void _updateVerifyWidgets();
    // availability of the old posts (1.6)
    QCheckBox      *_checkOldCB      = nullptr;
    QLabel         *_checkOldDaysLbl = nullptr;
    QSpinBox       *_checkOldDaysSB  = nullptr;
    QLabel         *_checkOldSampleLbl = nullptr;
    QSpinBox       *_checkOldSampleSB  = nullptr;
    QPushButton    *_checkOldNowButton = nullptr;
    QLabel         *_checkOldStatus  = nullptr;
    QLabel         *_checkOldHint    = nullptr;
    QCheckBox      *_limitSpeedCB = nullptr;   //!< Settings > Upload: limit the upload speed
    QDoubleSpinBox *_maxSpeedSB = nullptr;     //!< the limit in MB/s
    QLabel         *_limitSpeedHint = nullptr;
    QLineEdit      *_historyPathEdit;
    QPushButton    *_historyPathButton;
    QLabel         *_historyHint;
    QCheckBox      *_queueCB;
    QCheckBox      *_notifyOkCB = nullptr;
    QCheckBox      *_notifyErrCB = nullptr;
    QCheckBox      *_notifyTrayCB = nullptr;
    QComboBox      *_notifyWhenCB = nullptr;
    QPushButton    *_settingsCats[5] = {nullptr, nullptr, nullptr, nullptr, nullptr}; //!< categories of the Settings page
    QStackedWidget *_settingsStack = nullptr;
    QWidget        *_logHost = nullptr;          //!< the log of Quick Post and Auto Posting under the page: one line, opened with a click
    QPushButton    *_logToggle = nullptr;
    bool            _logOpen = false;            //!< closed at each start, so that the options have the room (opens by itself on an error)
    QFrame         *_firstSteps = nullptr;       //!< banner of the posts page: what to do before the first post
    QLabel         *_firstStepsText = nullptr;
    QPushButton    *_firstStepsButton = nullptr;
    QPushButton    *_updateButton = nullptr;     //!< "Version X available", at the bottom of the sidebar
    QCheckBox      *_updateCheckCB = nullptr;    //!< Settings, General: look for new versions at the start
    QString         _updateVersion, _updateUrl;
    int             _trayShown = 0;              //!< system notifications shown this session (diagnostic report)
    int             _firstStepsAction = -1;      //!< 0: open Servers, 1: open the newsgroups of Settings
    QLabel         *_notifyWhenLbl = nullptr;
    QLabel         *_notifyWhatLbl = nullptr, *_notifyWhereLbl = nullptr; //!< the two groups of the card: what is notified, where
    QLabel         *_notifyDiscordLbl = nullptr, *_notifyTgTokenLbl = nullptr, *_notifyTgChatLbl = nullptr, *_notifyWebhookLbl = nullptr;
    QLineEdit      *_notifyDiscordEdit = nullptr, *_notifyTgTokenEdit = nullptr, *_notifyTgChatEdit = nullptr, *_notifyWebhookEdit = nullptr;
    QPushButton    *_notifyTestButton = nullptr;
    QLabel         *_notifyMoreLbls[7] = {};      //!< Slack, ntfy, ntfy token, Gotify server, Gotify token, Pushover token, Pushover user
    QLineEdit      *_notifyMoreEdits[7] = {};
    QLabel         *_emailLbls[7] = {};           //!< server, port, security, user, password, from, to
    QLineEdit      *_emailHostEdit = nullptr, *_emailUserEdit = nullptr, *_emailPassEdit = nullptr, *_emailFromEdit = nullptr, *_emailToEdit = nullptr;
    QSpinBox       *_emailPortSB = nullptr;
    QComboBox      *_emailSecurityCB = nullptr;
    QLabel         *_emailHint = nullptr;
    QLabel         *_notifyHint = nullptr;
    QSystemTrayIcon *_tray = nullptr;   //!< icon in the notification area (created at the start or when the first system notification is shown)
    QMenu          *_trayMenu = nullptr;
    QAction        *_trayPauseAction = nullptr;
    QTimer         *_trayTimer = nullptr; //!< refreshes the tooltip of the icon (speed)
    int             _trayPostId = -1;     //!< the post opened by a click on the notification shown (-3: a saved search)
    int             _traySearchId = 0;    //!< the saved search opened by a click on the notification shown
    bool            _quitting = false;    //!< the user chose Quit in the menu of the icon
    bool            _trayHintShown = false;
    QCheckBox      *_reduceAnimCB = nullptr;
    QPushButton    *_searchButton = nullptr;   //!< side bar: quick search (Ctrl+K)
    QuickSearchDialog *_quickSearch = nullptr;
    //! the log of Quick Post and Auto Posting, kept to be filtered (all, warnings, errors)
    struct LogLine { QString html; QString text; int level; }; //!< level: 0 info, 1 warning, 2 error
    mutable QList<LogLine> _logLines;
    mutable int     _logFilter = 0;            //!< 0 all, 1 warnings and errors, 2 errors
    QString         _logSearch;
    QCheckBox      *_trayIconCB = nullptr;
    QCheckBox      *_trayOnCloseCB = nullptr;
    QLabel         *_queueHint;
    QLabel         *_transferHint = nullptr;
    QPushButton    *_exportSettingsButton = nullptr, *_importSettingsButton = nullptr;
    QLabel         *_supportHint;
    QPushButton    *_supportButton;
    QPushButton    *_themeButton;  //!< side bar: switch Auto / Light / Dark
    QPushButton    *_aboutButton;
    QLabel         *_postsTitle;
    QLabel         *_serversTitle;
    QLabel         *_serversSubtitle;
    QLabel         *_settingsTitle;
    QLabel         *_settingsSubtitle;
    QLabel         *_appVersion;
    GroupsEdit     *_groupsEdit   = nullptr; //!< newsgroups as chips (Settings)
    QComboBox      *_groupPolicyCB = nullptr; //!< all the groups / one per post / one per file
    QComboBox      *_themeCB;
    QLabel         *_themeLbl;
    QLabel         *_autoSaveHint;
    QMap<QString, QLabel*> _cardTitles;




public:
    void saveDiagnosticReport() { onDiagnosticReport(); }  //!< same as the button under the log (used by the Feedback window)
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    void init(NgPost *ngPost);
    void showFromOutside(const QStringList &nzbs); //!< a second start of ngPost: shows the window (even from the notification area) and opens the .nzb files
    void openNzbInTools(const QStringList &paths); //!< shows the page NZB tools with these NZB files (search, drop, double click on an .nzb)

    void updateProgress(const ProgressInfo &info); //!< progress bar, text under it and title of the window

    void updateServers();
    QStringList invalidGroups() const;  //!< the newsgroups that are not valid
    bool hasGroups() const;
    void showServersPage();
    void showGuidedPage();
    ServersWidget *serversWidget() const { return _servers; }
    QStringList groupsList() const;  //!< the newsgroups of the settings
    enum SettingsCategory { CAT_GENERAL, CAT_POST, CAT_NZB, CAT_NOTIFY, CAT_HISTORY, NB_CATS };
    void showSettingsPage(int category = -1); //!< -1: the category that was open
    void showWhatsNew();                      //!< opens the page What's new of the Help and closes the notice of the Home
    void updateFirstSteps();                  //!< shows what is missing before a first post (server, newsgroup), hides it when done
    bool checkGroups(); //!< false (and a message in the log) if the newsgroups can't be used to post
    void updateParams();
    void updateAutoPostingParams();

    QString fixedArchivePassword() const;

    //! a Quick Post form that is not shown: Auto Posting and Guided Post use it to prepare and start one post
    PostingWidget *newHiddenQuickPost(const QFileInfoList &files = QFileInfoList());
    void showPostsPage(int postId = -1); //!< page Posts, with \a postId selected (after a post was started)

    /*!
     * \brief starts what the user wants to post (Guided Post): one release in a new Quick Post tab,
     * everything else in Auto Posting. The pages do their usual checks (and fixes), the window of the items
     * already posted and the queue: nothing is posted in another way.
     * \return false when nothing was started (invalid request, checks cancelled, a folder already watched...)
     */
    bool startPost(const PostRequest &request);

    /*!
     * \brief what the checks before posting need (Quick Post, Auto Posting, Guided Post), from the current settings
     * \param nzbFile the nzb file that will be written (empty: none known yet)
     * \param watching a folder is watched: what will arrive is not known yet
     */
    PostChecker::Input checkInput(const QFileInfoList &files, bool hasFolder, const QString &nzbFile,
                                  bool passwordChecked, const QString &password, bool watching = false) const;

    void setJobLabel(const QString &postName); //!< name of the post in the bottom bar (empty: "Ready")

    void log(const QString &aMsg, bool newline = true, int level = 0) const; //!< log function for QString (level: NgPost::LOG_LEVEL)
    void logError(const QString &error); //!< log function for QString (opens the log if it is closed)

    bool useFixedPassword() const;
    bool hasAutoCompress() const;


    inline AutoPostWidget *autoWidget() const;

    void setPauseIcon(bool pause);

    static QColor        sPostingColor;
    static const QString sPostingIcon;
    static QColor        sPendingColor;
    static const QString sPendingIcon;
    static QColor        sDoneOKColor;
    static const QString sDoneOKIcon;
    static QColor        sDoneKOColor;
    static const QString sDoneKOIcon;
    static QColor        sArticlesFailedColor;

    static void setThemeColors(bool dark); //!< status colours readable on the light or the dark theme
    void onThemeApplied(); //!< called by NgPost::applyTheme (icons of the side bar...)
    void onHistoryUpdated(); //!< a post has been added in the history file

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *e) override;
    void dropEvent(QDropEvent *e) override;

    void _installWheelGuard(); //!< the wheel over a number box or a list that is not selected scrolls the page
    void closeEvent(QCloseEvent *event) override;
    void changeEvent(QEvent* event) override;

public slots:
    void onSetProgressBarRange(int nbArticles);


public slots:
    void scheduleAutoSave(); //!< to be called after any change of a setting (the save is delayed and grouped)
    void autoSaveForm(int tab); //!< same for a change of the form of Quick Post (0) or Auto Posting (1)

private slots:
    void onNavClicked(int id);
    void onPostTabChanged(int index);
    void onThemeSelected(int index);
    void onThemeButtonClicked();
    void onHistoryToggled(bool checked);
    void onQueueToggled(bool checked);
    void _startUpdateCheck();
    void _updateWhatsNew();                   //!< shows or hides the notice of the Home for the new version   //!< once a day, if the user did not turn it off: is there a newer release?
    void _offerQueue();   //!< at the start: the posts that were not finished (Resume / Discard / Decide later)
    void onHistoryPathClicked();
    void onAutoSave();
    void onDiagnosticReport();
    void onExportSettings();
    void onImportSettings();
    void _showTrayMessage(const QString &title, const QString &text, int postId = -1);
    void _openQuickSearch();                  //!< Ctrl+K
    void _fadeIn(QWidget *page);              //!< short fade when a page is shown (not with "Reduce animations")
    void _addLogLine(const QString &html, const QString &text, int level, bool partial = false) const;
    void _rebuildLog() const;                 //!< the log browser shows the lines that match the filter
    bool _logMatches(const LogLine &l) const;
    void _copyLogForReport();                 //!< copies the last lines of the log (masked) with the version and the system
    void _ensureTray();                       //!< creates the icon of the notification area with its menu
    void _updateTray();                       //!< tooltip (posts and speed) and text of "Pause all"
    void _showFromTray(int postId = -1);      //!< shows the window (and the post, if any)
    void _applyTraySettings();                //!< shows or hides the icon, and the behaviour when the window is closed

    void onObfucateToggled(bool checked);
    void _updatePosterWidgets();




    void onGenPoster();
    void onUniqueFromToggled(bool checked);
    void onRarPassToggled(bool checked);
    void onRarPassUpdated(const QString &fixedPass);
    void onArchivePass();
    void onAutoCompressToggled(bool checked);

    void onDebugToggled(bool checked);
    void onDebugValue(int value);

    void onSaveConfig();


    void toBeImplemented();

    void onNzbPathClicked();

    void onLangChanged(const QString &lang);

    void onShutdownToggled(bool checked);

    void onPauseClicked();

private:
    void _watchForAutoSave(QWidget *root, int tab); //!< tab: -1 global settings, 0 Quick Post, 1 Auto Posting
    void _saveConfig(bool quickTab, bool autoTab);
    QString _diagnosticReport() const;

    void _buildShell();          //!< side bar + pages (replaces the splitters of the original window)
    void _setLogOpen(bool open); //!< show or hide the log under Quick Post and Auto Posting
    QWidget *_buildSettingsPage();
    QFrame *_card(const QString &key, QGridLayout *&grid);
    void _retranslateShell();
    void _fixIconButtons();
    void _adaptIcons();
    void _adaptTabIcons();
    QColor _tabNormalColor() const;
    QIcon  _tabIcon(const QString &path) const;
    void _retranslateGroups();
    void _updateThemeButton();
    void _updateHistorySettings();
    static QIcon _navIcon(const QString &path, const QColor &normal, const QColor &checked);

    void _initServerBox();
    void _initPostingBox();



};

AutoPostWidget *MainWindow::autoWidget() const { return _autoPostTab; }

#endif // MAINWINDOW_H
