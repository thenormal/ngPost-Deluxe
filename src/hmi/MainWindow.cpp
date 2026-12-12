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

#include "MainWindow.h"
#include "GuidedPostWidget.h"
#include "AfterPostWidget.h"
#include "ui_MainWindow.h"
#include "PostingWidget.h"
#include "AutoPostWidget.h"
#include "ServersWidget.h"
#include "HistoryWidget.h"
#include "HelpWidget.h"
#include "PostsWidget.h"
#include "HomeWidget.h"
#include "IndexersWidget.h"
#include "DownloadersWidget.h"
#include "SearchWidget.h"
#include "NzbToolsWidget.h"
#include "QuickSearchDialog.h"
#include "utils/NfoWriter.h"
#include "utils/PostList.h"
#include "NgPost.h"
#include "nntp/NntpServerParams.h"
#include "nntp/NntpArticle.h"

#include <QDebug>
#include <QProgressBar>
#include <QDoubleSpinBox>
#include "GroupsEdit.h"
#include <QRegularExpression>
#include <QStyle>
#include <QLabel>
#include <QScreen>
#include <QMessageBox>
#include <QMenu>
#include <QButtonGroup>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QShortcut>
#include <QClipboard>
#include <QTimer>
#include <QLineEdit>
#include <QCheckBox>
#include <QPlainTextEdit>
#include <QSystemTrayIcon>
#include <QSpinBox>
#include <QJsonArray>
#include "AvailabilityMonitor.h"
#include <QComboBox>
#include <QFileDialog>
#include <QStorageInfo>
#include <QDateTime>
#include <QSysInfo>
#include <QThread>
#include <QSaveFile>
#include <QProcess>
#include <QDialog>
#include <QDialogButtonBox>
#include <QVBoxLayout>
#include <QStackedWidget>
#include "utils/Diagnostics.h"
#include "utils/VersionNumber.h"
#include "utils/LatencyStats.h"
#include "utils/Yenc.h"
#include "utils/MediaInfoReader.h"
#include <QDirIterator>
#include "PostingJob.h"
#include "PostQueue.h"
#include "RepostInfo.h"


QColor        MainWindow::sPostingColor = QColor(255,162, 0); // gold (#FFA200)
const QString MainWindow::sPostingIcon  = ":/icons/uploading.png";
QColor        MainWindow::sPendingColor = Qt::darkBlue;
const QString MainWindow::sPendingIcon  = ":/icons/pending.png";
QColor        MainWindow::sDoneOKColor  = Qt::darkGreen;
const QString MainWindow::sDoneOKIcon   = ":/icons/ok.png";
QColor        MainWindow::sDoneKOColor  = Qt::darkRed;
const QString MainWindow::sDoneKOIcon   = ":/icons/ko.png";
QColor        MainWindow::sArticlesFailedColor  = Qt::darkYellow;

void MainWindow::setThemeColors(bool dark)
{
    sPostingColor        = dark ? QColor("#ffb900") : QColor("#c87800");
    sPendingColor        = dark ? QColor("#6cb8ff") : QColor("#0050a0");
    sDoneOKColor         = dark ? QColor("#6ccb5f") : QColor("#107c10");
    sDoneKOColor         = dark ? QColor("#ff99a4") : QColor("#c42b1c");
    sArticlesFailedColor = dark ? QColor("#fce100") : QColor("#9d5d00");
}


MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    _ui(new Ui::MainWindow),
    _ngPost(nullptr),
    _state(STATE::IDLE),
    _quickJobTab(nullptr),
    _autoPostTab(nullptr),
    _servers(nullptr),
    _autoSaveTimer(new QTimer(this)),
    _autoSaveReady(false),
    _autoSaveQuickTab(false),
    _autoSaveAutoTab(false),
    _pages(nullptr), _nav(nullptr), _navButtons{nullptr, nullptr, nullptr, nullptr, nullptr, nullptr},
    _history(nullptr), _help(nullptr), _pauseIcon(true), _historyCB(nullptr), _duplicatesCB(nullptr), _historyPathEdit(nullptr), _historyPathButton(nullptr), _historyHint(nullptr), _queueCB(nullptr), _queueHint(nullptr), _supportHint(nullptr), _supportButton(nullptr),
    _themeButton(nullptr), _aboutButton(nullptr),
    _postsTitle(nullptr), _serversTitle(nullptr), _serversSubtitle(nullptr),
    _settingsTitle(nullptr), _settingsSubtitle(nullptr), _appVersion(nullptr),
    _themeCB(nullptr), _themeLbl(nullptr), _autoSaveHint(nullptr), _cardTitles()
{
    _autoSaveTimer->setSingleShot(true);
    _autoSaveTimer->setInterval(sAutoSaveDelayMs);
    connect(_autoSaveTimer, &QTimer::timeout, this, &MainWindow::onAutoSave);
    setAcceptDrops(true);

    _ui->setupUi(this);
    _buildShell();

    _ui->postSplitter->setStretchFactor(0, 3);
    _ui->postSplitter->setStretchFactor(1, 1);
    _ui->postSplitter->setCollapsible(0, false);


    _ui->progressBar->setRange(0, 100);
    updateProgress(ProgressInfo());

    QSize screenSize = qApp->screens()[0]->size();
    resize(screenSize * 0.8);
    setWindowIcon(QIcon(":/icons/ngPost.png"));
    setGeometry((screenSize.width() - width())/2,  (screenSize.height() - height())/2, width(), height());

    connect(_ui->clearLogButton, &QAbstractButton::clicked, this, [this](){ _logLines.clear(); _ui->logBrowser->clear(); });
    {   // filters of the log: all, warnings, errors, and a search box; a button copies the log to report a problem
        QHBoxLayout *row = new QHBoxLayout();
        row->setSpacing(6);
        QButtonGroup *grp = new QButtonGroup(this);
        const QStringList names = {tr("All"), tr("Warnings"), tr("Errors")};
        for (int i = 0; i < 3; ++i)
        {
            QPushButton *b = new QPushButton(names.at(i), _ui->logBox);
            b->setObjectName("filterChip");
            b->setCheckable(true);
            b->setChecked(i == 0);
            b->setCursor(Qt::PointingHandCursor);
            grp->addButton(b, i);
            row->addWidget(b);
        }
        connect(grp, QOverload<int>::of(&QButtonGroup::buttonClicked), this, [this](int id){ _logFilter = id; _rebuildLog(); });
        QLineEdit *search = new QLineEdit(_ui->logBox);
        search->setPlaceholderText(tr("Search in the log"));
        search->setClearButtonEnabled(true);
        connect(search, &QLineEdit::textChanged, this, [this](const QString &t){ _logSearch = t.trimmed(); _rebuildLog(); });
        row->addWidget(search, 1);
        static_cast<QVBoxLayout *>(_ui->logBox->layout())->insertLayout(0, row);
        QPushButton *copy = new QPushButton(tr("Copy for a report"), _ui->logBox);
        copy->setToolTip(tr("Copies the last lines of the log, with the version and the system, to paste in a message about a problem. "
                            "Passwords, usernames and file names are masked: read it before you share it."));
        connect(copy, &QAbstractButton::clicked, this, &MainWindow::_copyLogForReport);
        _ui->horizontalLayout->insertWidget(_ui->horizontalLayout->indexOf(_ui->diagReportButton), copy);
    }
    new QShortcut(QKeySequence("Ctrl+K"), this, [this](){ _openQuickSearch(); });
    connect(_ui->debugBox,       &QAbstractButton::toggled, this,            &MainWindow::onDebugToggled);
    connect(_ui->pauseButton,    &QAbstractButton::clicked, this,            &MainWindow::onPauseClicked);

#if QT_VERSION < QT_VERSION_CHECK(5, 12, 0)
    connect(_ui->debugSB, static_cast<void(QSpinBox::*)(int)>(&QSpinBox::valueChanged), this, &MainWindow::onDebugValue);
#else
    connect(_ui->debugSB,   qOverload<int>(&QSpinBox::valueChanged),   this,    &MainWindow::onDebugValue);
#endif
}

MainWindow::~MainWindow()
{
    delete _ui;
}

void MainWindow::init(NgPost *ngPost)
{
    _ngPost = ngPost;

    _quickJobTab = new PostingWidget(ngPost, this, 1);
    _autoPostTab = new AutoPostWidget(ngPost, this);

    _ui->debugBox->setChecked(_ngPost->debugMode());
    _ui->debugSB->setEnabled(_ngPost->debugMode());

    QTabBar *tabBar = _ui->postTabWidget->tabBar();
    tabBar->setContextMenuPolicy(Qt::CustomContextMenu);
    tabBar->setElideMode(Qt::TextElideMode::ElideNone);
    tabBar->setIconSize({18, 18});

    _ui->postTabWidget->clear();
    _ui->postTabWidget->setUsesScrollButtons(true);
    _ui->postTabWidget->addTab(_quickJobTab, _tabIcon(":/icons/quick.png"), _ngPost->quickJobName());
    tabBar->setTabData(0, ":/icons/quick.png");
    tabBar->setTabToolTip(0, tr("Default %1").arg(_ngPost->quickJobName()));
    _ui->postTabWidget->addTab(_autoPostTab, _tabIcon(":/icons/auto.png"), _ngPost->folderMonitoringName());
    tabBar->setTabData(1, ":/icons/auto.png");
    tabBar->setTabToolTip(1, _ngPost->folderMonitoringName());
    // the posts have their own page (Posts): Quick Post and Auto Posting are only forms, chosen in the side bar
    tabBar->hide();
    _ui->postTabWidget->installEventFilter(this);

    setJobLabel(QString());


    for (const QString &lang : _ngPost->languages())
        _ui->langCB->addItem(QIcon(QString(":/icons/flag_%1.png").arg(lang.toUpper())), lang.toUpper(), lang);
    _ui->langCB->setCurrentText(_ngPost->_lang.toUpper());
    connect(_ui->langCB, &QComboBox::currentTextChanged, this, &MainWindow::onLangChanged);

    _initServerBox();
    _initPostingBox();
    _quickJobTab->init();
    _autoPostTab->init();

    // autosave: watch the global settings, the servers, the default Quick Post and the Auto Posting tabs
    _watchForAutoSave(_pages->widget(PAGE_SETTINGS), -1);
    _watchForAutoSave(_quickJobTab, 0);
    _watchForAutoSave(_autoPostTab, 1);
    connect(_ngPost, &NgPost::profilesChanged, this, [this](){ _autoSaveQuickTab = _autoSaveAutoTab = true; scheduleAutoSave(); }); // profile saved or deleted
    connect(_ngPost, &NgPost::nfoOptionsChanged, this, &MainWindow::scheduleAutoSave); // NFO options (also the text and the MediaInfo path)
    QTimer::singleShot(0, this, [this](){ _autoSaveReady = true; }); // after the initialisation of the widgets

    _ui->goCmdButton->hide();

    // history page
    _history = new HistoryWidget(_ngPost, _pages);
    QWidget *placeholder = _pages->widget(PAGE_HISTORY);
    _pages->insertWidget(PAGE_HISTORY, _history);
    _pages->removeWidget(placeholder);
    // "Post again" in the history: the files go to Quick Post, to check them and press Post
    connect(_history, &HistoryWidget::postAgain, this, [this](const QStringList &paths) {
        _navButtons[NAV_QUICK]->click();
        _quickJobTab->addPaths(paths);
    });
    placeholder->deleteLater();
    // help page (offline pages embedded in the program)
    _help = new HelpWidget(_pages);
    _pages->insertWidget(PAGE_HELP, _help);
    _help->setLanguage(_ngPost->_lang);
    // Guided Post wizard
    _guided = new GuidedPostWidget(_ngPost, this, _pages);
    _pages->insertWidget(PAGE_GUIDED, _guided);
    // page Posts: all the posts of the session
    _posts = new PostsWidget(_ngPost, this, _pages);
    _pages->insertWidget(PAGE_LIST, _posts);
    // page Home: the numbers of the day, the speed, the notices and the posts
    _home = new HomeWidget(_ngPost, _pages);
    _pages->insertWidget(PAGE_HOME, _home);
    // page Search: the indexers
    _installWheelGuard();
    _search = new SearchWidget(_ngPost, _pages);
    _pages->insertWidget(PAGE_SEARCH, _search);
    _nzbTools = new NzbToolsWidget(_pages);
    _pages->insertWidget(PAGE_NZB, _nzbTools);
    connect(_search, &SearchWidget::settingsChanged, this, &MainWindow::scheduleAutoSave);
    connect(_search, &SearchWidget::viewNzbRequested, this, &MainWindow::openNzbInTools);
    connect(_search, &SearchWidget::addIndexerRequested, this, [this](){
        _navButtons[NAV_SERVERS]->click();
        _indexersBox->addNew();
    });
    // saved searches: number of new posts next to Search, and a notice when a check finds new posts
    auto searchBadge = [this](int fresh){
        _searchBadge->setText(QString::number(fresh));
        _searchBadge->setToolTip(tr("%n new post(s) in the saved searches", "", fresh));
        _searchBadge->setVisible(fresh > 0);
    };
    connect(_search, &SearchWidget::freshChanged, this, searchBadge);
    searchBadge(_search->freshCount());
    connect(_search, &SearchWidget::savedFound, this, [this](int id, const QString &name, int count){
        if (!_ngPost->_notifier.settings().tray)
            return;
        _traySearchId = id;
        _showTrayMessage(tr("Saved search: %1").arg(name), tr("%n new post(s). Click to see them.", "", count), -3);
    });
    connect(_search, &SearchWidget::addDownloaderRequested, this, [this](){
        _navButtons[NAV_SERVERS]->click();
        _downloadersBox->addNew();
    });
    connect(_home, &HomeWidget::newPostRequested, this, [this](){ _navButtons[NAV_QUICK]->click(); });
    connect(_home, &HomeWidget::checkNzbRequested, this, [this](){ _navButtons[NAV_HISTORY]->click(); _history->openCheckNzb(); });
    connect(_home, &HomeWidget::showPostsRequested, this, [this](){ _navButtons[NAV_LIST]->click(); });
    connect(_home, &HomeWidget::showHistoryRequested, this, [this](){ _navButtons[NAV_HISTORY]->click(); });
    connect(_home, &HomeWidget::checkAgainRequested, this, [this](const HistoryWidget::Entry &entry){ _history->checkAgain(entry); });
    connect(_home, &HomeWidget::postAgainRequested, this, [this](const QStringList &paths){
        _navButtons[NAV_QUICK]->click();
        _quickJobTab->addPaths(paths);
    });
    connect(_home, &HomeWidget::addServerRequested, this, &MainWindow::showServersPage);
    connect(_home, &HomeWidget::addGroupRequested, this, [this](){ showSettingsPage(CAT_POST); });
    connect(_home, &HomeWidget::importRequested, this, &MainWindow::onImportSettings);
    connect(_home, &HomeWidget::whatsNewRequested, this, &MainWindow::showWhatsNew);
    connect(_home, &HomeWidget::whatsNewClosed, this, [this](){
        _ngPost->_lastSeenVersion = NgPost::sVersion;
        _updateWhatsNew();
        scheduleAutoSave();
    });
    connect(_history, &HistoryWidget::reloaded, _home, &HomeWidget::reloadHistory);
    // side bar: how many posts are not finished, on the entry Posts
    if (_ngPost->postList())
    {
        auto updateBadge = [this](){
            const int n = _ngPost->postList()->countActive();
            _postsBadge->setText(QString::number(n));
            _postsBadge->setVisible(n > 0);
        };
        connect(_ngPost->postList(), &PostList::postAdded,   this, updateBadge);
        connect(_ngPost->postList(), &PostList::postChanged, this, updateBadge);
        connect(_ngPost->postList(), &PostList::postRemoved, this, updateBadge);
        updateBadge();
    }
    connect(_quickJobTab, &PostingWidget::postQueued, this, [this](int postId){ showPostsPage(postId); });
    _historyCB->setChecked(_ngPost->_historyEnabled);
    _updateHistorySettings();
    connect(_historyCB,         &QAbstractButton::toggled, this, &MainWindow::onHistoryToggled);
    _genSfvCB->setChecked(_ngPost->_genSfv);
    connect(_genSfvCB, &QAbstractButton::toggled, this, [this](bool checked) {
        _ngPost->_genSfv = checked;
        scheduleAutoSave();
    });
    _verifyCB->setChecked(_ngPost->_verifyPosts);
    _verifyWaitSB->setValue(_ngPost->_verifyWait);
    _verifyTriesSB->setValue(_ngPost->_verifyTries);
    _verifyRepostCB->setChecked(_ngPost->_verifyRepost);
    _updateVerifyWidgets();
    connect(_verifyCB, &QAbstractButton::toggled, this, [this](bool checked) {
        _ngPost->_verifyPosts = checked;
        _updateVerifyWidgets();
        scheduleAutoSave();
    });
    connect(_verifyRepostCB, &QAbstractButton::toggled, this, [this](bool checked) {
        _ngPost->_verifyRepost = checked;
        scheduleAutoSave();
    });
    connect(_verifyWaitSB, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int sec) {
        _ngPost->_verifyWait = sec;
        scheduleAutoSave();
    });
    connect(_verifyTriesSB, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int nb) {
        _ngPost->_verifyTries = nb;
        scheduleAutoSave();
    });
    _checkOldCB->setChecked(_ngPost->_checkOld);
    _checkOldDaysSB->setValue(qMax(1, _ngPost->_checkOldDays));
    _checkOldSampleSB->setValue(_ngPost->_checkOldSample);
    connect(_checkOldCB, &QAbstractButton::toggled, this, [this](bool checked) {
        _ngPost->_checkOld = checked;
        _ngPost->updateAvailabilityMonitor();
        scheduleAutoSave();
    });
    connect(_checkOldDaysSB, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int days) {
        _ngPost->_checkOldDays = days;
        scheduleAutoSave();
    });
    connect(_checkOldSampleSB, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int nb) {
        _ngPost->_checkOldSample = nb;
        scheduleAutoSave();
    });
    {
        AvailabilityMonitor *mon = _ngPost->availability();
        connect(_checkOldNowButton, &QPushButton::clicked, this, [this, mon]() {
            if (mon->isRunning())
                mon->abort();
            else if (!mon->runNow(true)) // every post of the History, even the ones checked recently
                _checkOldStatus->setText(_ngPost->isPosting() ? tr("Not now: a post is being uploaded.")
                                                              : tr("No post to check: the History has no NZB file that still exists."));
        });
        connect(mon, &AvailabilityMonitor::passStarted, this, [this](int nb) {
            _checkOldNowButton->setText(tr("Stop"));
            _checkOldStatus->setText(tr("Checking %1 post(s)...").arg(nb));
        });
        connect(mon, &AvailabilityMonitor::postChecked, this, [this, mon](const QString &name, const QString &) {
            _checkOldStatus->setText(tr("%1 checked (%2 with missing Articles so far)").arg(name).arg(mon->nbWithMissing()));
        });
        connect(mon, &AvailabilityMonitor::passFinished, this, [this](int nb, int nbMissing) {
            _checkOldNowButton->setText(tr("Check now"));
            _checkOldStatus->setText(tr("Last check: %1 post(s), %2 with missing Articles (see the History)").arg(nb).arg(nbMissing));
        });
    }
    _duplicatesCB->setChecked(_ngPost->_checkDuplicates);
    connect(_duplicatesCB,      &QAbstractButton::toggled, this, [this](bool checked){ _ngPost->_checkDuplicates = checked; });
    _afterPostBox->load(_ngPost);
    _searchHistoryCB->setChecked(_ngPost->_searchHistory);
    connect(_searchHistoryCB, &QAbstractButton::toggled, this, [this](bool checked) {
        _ngPost->_searchHistory = checked;
        _searchHistoryClearButton->setEnabled(checked);
        _search->reloadHistory();
        scheduleAutoSave();
    });
    _searchHistoryClearButton->setEnabled(_ngPost->_searchHistory);
    connect(_searchHistoryClearButton, &QPushButton::clicked, this, [this]() {
        _search->clearHistory();
        _searchHistoryClearButton->setText(tr("Cleared"));
        QTimer::singleShot(2000, this, [this](){ _searchHistoryClearButton->setText(tr("Clear the searches")); });
    });
    _limitSpeedCB->setChecked(_ngPost->_limitSpeed);
    _maxSpeedSB->setValue(_ngPost->_maxSpeed);
    _maxSpeedSB->setEnabled(_ngPost->_limitSpeed);
    connect(_limitSpeedCB, &QAbstractButton::toggled, this, [this](bool checked) {
        _ngPost->_limitSpeed = checked;
        _maxSpeedSB->setEnabled(checked);
        _ngPost->applySpeedLimit(); // at once, also for the posts in progress
        scheduleAutoSave();
    });
    connect(_maxSpeedSB, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double mbps) {
        _ngPost->_maxSpeed = mbps;
        _ngPost->applySpeedLimit();
        scheduleAutoSave();
    });
    {
        Notifier::Settings &ns = _ngPost->_notifier.settings();
        _notifyOkCB->setChecked(ns.onSuccess);
        _notifyErrCB->setChecked(ns.onErrors);
        _notifyTrayCB->setChecked(ns.tray);
        _notifyWhenCB->setCurrentIndex(ns.allDone ? 0 : 1);
        _notifyDiscordEdit->setText(ns.discord);
        _notifyTgTokenEdit->setText(ns.telegramToken);
        _notifyTgChatEdit->setText(ns.telegramChat);
        _notifyWebhookEdit->setText(ns.webhook);
        QString *more[7] = {&ns.slack, &ns.ntfy, &ns.ntfyToken, &ns.gotifyUrl, &ns.gotifyToken, &ns.pushoverToken, &ns.pushoverUser};
        for (int i = 0; i < 7; ++i)
        {
            _notifyMoreEdits[i]->setText(*more[i]);
            connect(_notifyMoreEdits[i], &QLineEdit::textChanged, this, [this, i](const QString &t){
                Notifier::Settings &s = _ngPost->_notifier.settings();
                QString *f[7] = {&s.slack, &s.ntfy, &s.ntfyToken, &s.gotifyUrl, &s.gotifyToken, &s.pushoverToken, &s.pushoverUser};
                *f[i] = t.trimmed();
            });
        }
        _emailHostEdit->setText(ns.emailHost);
        _emailPortSB->setValue(ns.emailPort);
        _emailSecurityCB->setCurrentIndex(ns.emailSecurity == "ssl" ? 1 : (ns.emailSecurity == "none" ? 2 : 0));
        _emailUserEdit->setText(ns.emailUser);
        _emailPassEdit->setText(ns.emailPass);
        _emailFromEdit->setText(ns.emailFrom);
        _emailToEdit->setText(ns.emailTo);
        connect(_emailHostEdit, &QLineEdit::textChanged, this, [this](const QString &t){ _ngPost->_notifier.settings().emailHost = t.trimmed(); });
        connect(_emailPortSB, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int v){ _ngPost->_notifier.settings().emailPort = static_cast<quint16>(v); });
        connect(_emailSecurityCB, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx){
            _ngPost->_notifier.settings().emailSecurity = idx == 1 ? "ssl" : (idx == 2 ? "none" : "starttls");
            if (idx == 1 && _emailPortSB->value() == 587) _emailPortSB->setValue(465);
            else if (idx == 0 && _emailPortSB->value() == 465) _emailPortSB->setValue(587);
        });
        connect(_emailUserEdit, &QLineEdit::textChanged, this, [this](const QString &t){ _ngPost->_notifier.settings().emailUser = t.trimmed(); });
        connect(_emailPassEdit, &QLineEdit::textChanged, this, [this](const QString &t){ _ngPost->_notifier.settings().emailPass = t; });
        connect(_emailFromEdit, &QLineEdit::textChanged, this, [this](const QString &t){ _ngPost->_notifier.settings().emailFrom = t.trimmed(); });
        connect(_emailToEdit,   &QLineEdit::textChanged, this, [this](const QString &t){ _ngPost->_notifier.settings().emailTo = t.trimmed(); });
        connect(_notifyOkCB,   &QAbstractButton::toggled, this, [this](bool on){ _ngPost->_notifier.settings().onSuccess = on; });
        connect(_notifyErrCB,  &QAbstractButton::toggled, this, [this](bool on){ _ngPost->_notifier.settings().onErrors = on; });
        connect(_notifyTrayCB, &QAbstractButton::toggled, this, [this](bool on){ _ngPost->_notifier.settings().tray = on; });
        connect(_notifyWhenCB, static_cast<void(QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this,
                [this](int idx){ _ngPost->_notifier.settings().allDone = (idx == 0); });
        connect(_notifyDiscordEdit,   &QLineEdit::textChanged, this, [this](const QString &t){ _ngPost->_notifier.settings().discord = t.trimmed(); });
        connect(_notifyTgTokenEdit,   &QLineEdit::textChanged, this, [this](const QString &t){ _ngPost->_notifier.settings().telegramToken = t.trimmed(); });
        connect(_notifyTgChatEdit,    &QLineEdit::textChanged, this, [this](const QString &t){ _ngPost->_notifier.settings().telegramChat = t.trimmed(); });
        connect(_notifyWebhookEdit,   &QLineEdit::textChanged, this, [this](const QString &t){ _ngPost->_notifier.settings().webhook = t.trimmed(); });
        connect(_notifyTestButton,    &QAbstractButton::clicked, this, [this](){
            QMessageBox::information(this, tr("Notifications"), _ngPost->_notifier.sendTest(_ngPost->appName()));
        });
        connect(&_ngPost->_notifier, &Notifier::trayMessage, this, &MainWindow::_showTrayMessage);
    }
    connect(_exportSettingsButton, &QAbstractButton::clicked, this, &MainWindow::onExportSettings);
    connect(_importSettingsButton, &QAbstractButton::clicked, this, &MainWindow::onImportSettings);
    _queueCB->setChecked(_ngPost->_queueEnabled);
    connect(_queueCB,           &QAbstractButton::toggled, this, &MainWindow::onQueueToggled);
    _navButtons[_ngPost->_homeStart ? NAV_HOME : NAV_LIST]->click(); // the page shown at the start
    QTimer::singleShot(1500, this, [this](){ // after the windows of the start, one question after the other
        _offerQueue();
        _autoPostTab->offerResumeWatching();
    });
    // new versions: only an announcement (button in the sidebar), once a day
    _reduceAnimCB->setChecked(_ngPost->_reduceAnimations);
    connect(_reduceAnimCB, &QAbstractButton::toggled, this, [this](bool on){
        _ngPost->_reduceAnimations = on;
        if (_quickSearch) _quickSearch->deleteLater();   // (built again with the new choice)
        _quickSearch = nullptr;
        scheduleAutoSave();
    });
    _trayIconCB->setChecked(_ngPost->_trayIcon);
    _trayOnCloseCB->setChecked(_ngPost->_trayOnClose);
    connect(_trayIconCB, &QAbstractButton::toggled, this, [this](bool on){ _ngPost->_trayIcon = on; _applyTraySettings(); scheduleAutoSave(); });
    connect(_trayOnCloseCB, &QAbstractButton::toggled, this, [this](bool on){ _ngPost->_trayOnClose = on; _applyTraySettings(); scheduleAutoSave(); });
    _applyTraySettings();
    _homeStartCB->setChecked(_ngPost->_homeStart);
    connect(_homeStartCB, &QAbstractButton::toggled, this, [this](bool on){ _ngPost->_homeStart = on; scheduleAutoSave(); });
    _updateCheckCB->setChecked(_ngPost->_checkUpdates);
    connect(_updateCheckCB, &QAbstractButton::toggled, this, [this](bool on){ _ngPost->_checkUpdates = on; scheduleAutoSave(); });
    connect(&_ngPost->_updateChecker, &UpdateChecker::answered, this, [this](){
        _ngPost->_updateLastCheck = QDate::currentDate().toString(Qt::ISODate);
        scheduleAutoSave();
    });
    connect(&_ngPost->_updateChecker, &UpdateChecker::newerVersion, this, [this](const QString &version, const QString &url){
        _updateVersion = version;
        _updateUrl     = url;
        _updateButton->setText(tr("Version %1 available").arg(version));
        _updateButton->show();
        _ngPost->_log(tr("A new version of ngPost Deluxe is available: %1 (%2)").arg(version, url));
    });
    QTimer::singleShot(4000, this, &MainWindow::_startUpdateCheck); // after the start, never in the way
    connect(_historyPathButton, &QAbstractButton::clicked, this, &MainWindow::onHistoryPathClicked);
    if (_ngPost->_historyEnabled && !_ngPost->_historyKeyInConfig)
    {
        // first start with the history: tell the user once (the key "history" is then saved in the config)
        QTimer::singleShot(600, this, [this](){
            QMessageBox::information(this, tr("History of the uploads"),
                tr("ngPost Deluxe now keeps the history of your uploads (History page).\n\n"
                   "Be careful: the history file also records the password of each archive in clear text, "
                   "so you can always open your releases again. It stays on this computer and is never sent "
                   "anywhere, but anyone using this computer can read it.\n\n"
                   "File: %1\n\nYou can turn the history off in the Settings.").arg(
                    QDir::toNativeSeparators(_ngPost->historyFile())));
            _ngPost->_historyKeyInConfig = true;
            scheduleAutoSave();
        });
    }

    _themeCB->setCurrentIndex(_ngPost->theme() == "light" ? 1 : _ngPost->theme() == "dark" ? 2 : 0);
    connect(_themeCB, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onThemeSelected);
    connect(_ui->postTabWidget, &QTabWidget::currentChanged, this, &MainWindow::onPostTabChanged);
    _appVersion->setText(QString("v%1").arg(NgPost::versionLabel()));
    _retranslateShell();
    onThemeApplied();
    _fixIconButtons();
    // the log is closed by default: a line "Log" under the page, opened with a click (and by itself on an error)
    _logHost = new QWidget();
    QVBoxLayout *logHostLayout = new QVBoxLayout(_logHost);
    logHostLayout->setContentsMargins(0, 0, 0, 0);
    logHostLayout->setSpacing(2);
    _logToggle = new QPushButton(_logHost);
    _logToggle->setObjectName("linkButton");
    _logToggle->setCursor(Qt::PointingHandCursor);
    connect(_logToggle, &QAbstractButton::clicked, this, [this](){ _setLogOpen(!_logOpen); });
    logHostLayout->addWidget(_logToggle, 0, Qt::AlignLeft);
    _ui->postSplitter->replaceWidget(1, _logHost);
    _ui->postSplitter->setCollapsible(1, false); // the line "Log" never disappears
    _logHost->show();   // a widget that changes parent is hidden
    logHostLayout->addWidget(_ui->logBox);
    _setLogOpen(false);
//    connect(_ui->goCmdButton, &QAbstractButton::clicked, _ngPost, &NgPost::onGoCMD, Qt::QueuedConnection);

    updateProgress(ProgressInfo());
}


void MainWindow::updateProgress(const ProgressInfo &info)
{
    QProgressBar *bar = _ui->progressBar;

    // bar: busy (animated) while the files are packed, then the Articles
    const bool verifying = info.phase == ProgressInfo::VERIFYING;
    if (info.phase == ProgressInfo::COMPRESSING || info.phase == ProgressInfo::PAR2
            || (info.phase == ProgressInfo::UPLOADING && info.nbTotal == 0)
            || (verifying && (info.verifyWaiting || info.verifyTotal <= 0)))
        bar->setRange(0, 0); // busy: waiting before asking the server
    else if (verifying)
    {   // once uploaded, the bar starts again for the verification of the Articles
        bar->setRange(0, info.verifyTotal);
        bar->setValue(qMin(info.verifyDone, info.verifyTotal));
    }
    else
    {
        bar->setRange(0, static_cast<int>(qMax(info.nbTotal, 1u)));
        bar->setValue(static_cast<int>(info.nbUploaded));
    }

    // color of the bar (cf theme.qss)
    QString state;
    if (info.paused)
        state = "paused";
    else if (info.phase == ProgressInfo::DONE)
        state = info.nbFailed ? "warn" : "done";
    else if (info.phase == ProgressInfo::ABORTED)
        state = "error";
    if (bar->property("state").toString() != state)
    {
        bar->setProperty("state", state);
        bar->style()->unpolish(bar);
        bar->style()->polish(bar);
    }

    // text: the least important details are dropped when the window is narrow
    QStringList parts = NgPost::progressParts(info);
    const QString sep = QString::fromUtf8("  \u00b7  ");
    int maxWidth = qMax(260, width() * 45 / 100);
    QString text;
    for (int nb = parts.size() ; nb > 0 ; --nb)
    {
        text = QStringList(parts.mid(0, nb)).join(sep);
        if (_ui->uploadLbl->fontMetrics().horizontalAdvance(text) <= maxWidth)
            break;
    }
    _ui->uploadLbl->setText(text);
    _ui->uploadLbl->setToolTip(parts.join("\n"));

    // percentage in the title of the window (visible when it is minimized)
    QString title = windowTitle();
    title.remove(QRegularExpression(QString::fromUtf8(" \u2013 \\d+%$")));
    if (info.phase == ProgressInfo::UPLOADING && info.nbTotal)
        title += QString::fromUtf8(" \u2013 %1%").arg(static_cast<int>(100. * info.nbUploaded / info.nbTotal));
    else if (verifying && info.verifyTotal > 0 && !info.verifyWaiting)
        title += QString::fromUtf8(" \u2013 %1%").arg(static_cast<int>(100. * info.verifyDone / info.verifyTotal));
    if (title != windowTitle())
        setWindowTitle(title);
}

bool MainWindow::_logMatches(const LogLine &l) const
{
    if (_logFilter == 1 && l.level < 1)
        return false;
    if (_logFilter == 2 && l.level < 2)
        return false;
    return _logSearch.isEmpty() || l.text.contains(_logSearch, Qt::CaseInsensitive);
}

void MainWindow::_addLogLine(const QString &html, const QString &text, int level, bool partial) const
{
    if (partial && !_logLines.isEmpty())
    {   // text written without a new line: it goes at the end of the last line
        _logLines.last().html += text.toHtmlEscaped();
        _logLines.last().text += text;
        if (_logMatches(_logLines.last()))
        {
            _ui->logBrowser->insertPlainText(text);
            _ui->logBrowser->moveCursor(QTextCursor::End);
        }
        return;
    }
    _logLines.append({html, text, level});
    while (_logLines.size() > 5000)
        _logLines.removeFirst();
    if (_logMatches(_logLines.last()))
        _ui->logBrowser->append(html);
}

void MainWindow::_rebuildLog() const
{
    _ui->logBrowser->clear();
    for (const LogLine &l : _logLines)
        if (_logMatches(l))
            _ui->logBrowser->append(l.html);
}

void MainWindow::log(const QString &aMsg, bool newline, int level) const
{
    if (newline && level != NgPost::LOG_INFO)
    {
        // colors readable on both the light and the dark theme
        bool dark = _ui->logBrowser->palette().base().color().lightness() < 128;
        QString color;
        bool bold = false;
        switch (level)
        {
        case NgPost::LOG_PHASE: color = dark ? "#6cb0ff" : "#1a5fb4"; bold = true; break;
        case NgPost::LOG_OK:    color = dark ? "#5fd38a" : "#1e7e34"; break;
        case NgPost::LOG_WARN:  color = dark ? "#ffb454" : "#b45f06"; break;
        default:                color = dark ? "#9a9a9a" : "#7a7a7a"; break; // LOG_DEBUG
        }
        _addLogLine(QString("<span style='color:%1;%2'>%3</span>").arg(
                        color, bold ? "font-weight:bold;" : "",
                        aMsg.toHtmlEscaped().replace("\n", "<br/>")),
                    aMsg, level == NgPost::LOG_WARN ? 1 : 0);
    }
    else if (newline)
        _addLogLine(aMsg, aMsg, 0);
    else
        _addLogLine(QString(), aMsg, 0, true);
}

void MainWindow::logError(const QString &error)
{
    _addLogLine(QString("<font color='red'>%1</font><br/>\n").arg(error), error, 2);
    _setLogOpen(true); // an error must not stay hidden
}

void MainWindow::_setLogOpen(bool open)
{
    if (!_logHost)
        return;
    _logOpen = open;
    _ui->logBox->setVisible(open);
    _logToggle->setText((open ? QString::fromUtf8("\u25be ") : QString::fromUtf8("\u25b8 ")) + tr("Log"));
    QSplitter *sp = _ui->postSplitter;
    sp->handle(1)->setEnabled(open);
    if (open)
    {
        _logHost->setMinimumHeight(0);
        _logHost->setMaximumHeight(QWIDGETSIZE_MAX);
        sp->setStretchFactor(1, 1);
        sp->setSizes({3000, 1000}); // 3/4 for the post, 1/4 for the log
    }
    else
    {
        // one line: the options of the post get all the room
        const int h = _logToggle->sizeHint().height() + 6;
        _logHost->setFixedHeight(h);
        sp->setStretchFactor(1, 0);
        // the splitter keeps the sizes of the open Log: tell it that the line is h pixels and the rest is for the post
        sp->setSizes({QWIDGETSIZE_MAX, h});
    }
}

bool MainWindow::useFixedPassword() const
{
    return _ui->rarPassCB->isChecked();
}

bool MainWindow::hasAutoCompress() const
{
    return _ui->autoCompressCB->isChecked();
}

#include <QKeyEvent>
#include "WheelGuard.h"

void MainWindow::_installWheelGuard()
{
    qApp->installEventFilter(new WheelGuard(this));
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    if (event->type() == QEvent::KeyPress && obj == _ui->postTabWidget)
    {
        QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
        qDebug() << "[MainWindow] getting key event: " << keyEvent->key();
        int currentTabIdx = _ui->postTabWidget->currentIndex();
        if (currentTabIdx == 1)
            static_cast<AutoPostWidget*>(_ui->postTabWidget->currentWidget())->handleKeyEvent(keyEvent);
        else if (currentTabIdx == 0)
            _quickJobTab->handleKeyEvent(keyEvent);
    }
    return QObject::eventFilter(obj, event);
}

#include <QMimeData>
void MainWindow::dragEnterEvent(QDragEnterEvent *e)
{
    if (e->mimeData()->hasUrls())
        e->acceptProposedAction();
}

void MainWindow::openNzbInTools(const QStringList &paths)
{
    if (!_nzbTools || paths.isEmpty())
        return;
    _navButtons[NAV_NZB]->click();
    _nzbTools->addFiles(paths);
    show();
    raise();
    activateWindow();
}

void MainWindow::dropEvent(QDropEvent *e)
{
    if (_guided && _pages->currentIndex() == PAGE_GUIDED)
    {
        _guided->handleDropEvent(e);
        return;
    }
    int currentTabIdx = _ui->postTabWidget->currentIndex();
    if (_pages->currentIndex() == PAGE_POSTS)
    {
        if (currentTabIdx == 1)
            _autoPostTab->handleDropEvent(e);
        else if (currentTabIdx == 0)
            _quickJobTab->handleDropEvent(e);
        return;
    }
    // NZB files dropped on any other page: they are opened in the page NZB tools, not prepared as files to post
    QStringList nzbs;
    bool onlyNzb = !e->mimeData()->urls().isEmpty();
    for (const QUrl &url : e->mimeData()->urls())
    {
        if (url.isLocalFile() && url.toLocalFile().endsWith(".nzb", Qt::CaseInsensitive))
            nzbs << url.toLocalFile();
        else
            onlyNzb = false;
    }
    if (onlyNzb)
    {
        openNzbInTools(nzbs);
        return;
    }
    // any other page (Home, Posts, Servers, Settings...): the files go to Quick Post, ready to be posted
    // (an NZB dropped on the History page is checked by the page itself)
    bool hasFiles = false;
    for (const QUrl &url : e->mimeData()->urls())
        hasFiles = hasFiles || url.isLocalFile();
    if (!hasFiles)
        return;
    _navButtons[NAV_QUICK]->click();
    _ui->postTabWidget->setCurrentIndex(0);
    _quickJobTab->handleDropEvent(e);
}


void MainWindow::closeEvent(QCloseEvent *event)
{
    if (_autoSaveTimer->isActive()) // a change not saved yet
    {
        _autoSaveTimer->stop();
        onAutoSave();
    }
    // the option "keep running in the notification area": the window is hidden, the posts go on
    if (_ngPost->_trayOnClose && !_quitting && QSystemTrayIcon::isSystemTrayAvailable() && _tray && _tray->isVisible())
    {
        hide();
        if (!_trayHintShown)
        {
            _trayHintShown = true;
            _tray->showMessage(QString::fromUtf8(NgPost::sAppName), tr("The program keeps running here. Right click the icon to quit."), QSystemTrayIcon::Information, 6000);
        }
        event->ignore();
        return;
    }
    if (_ngPost->hasPostingJobs())
    {
        int res = QMessageBox::question(this,
                                        tr("close while still posting?"),
                                        tr("ngPost is currently posting.\nAre you sure you want to quit?"),
                                        QMessageBox::Yes,
                                        QMessageBox::No);
        if (res == QMessageBox::Yes)
        {
            _ngPost->closeAllPostingJobs();
            event->accept();
        }
        else
            event->ignore();

    }
    else
        event->accept();
    if (event->isAccepted() && !qApp->quitOnLastWindowClosed())
        qApp->quit();
}

void MainWindow::changeEvent(QEvent *event)
{
    if(event)
    {
        QTabBar *tabBar = _ui->postTabWidget->tabBar();
        switch(event->type()) {
        // this event is send if a translator is loaded
        case QEvent::LanguageChange:
            qDebug() << "MainWindow::changeEvent";
            _ui->retranslateUi(this);
            _ui->shutdownCB->setToolTip(tr("Shutdown computer when all the current Posts are done (with command: %1)").arg(
                                            _ngPost->_shutdownCmd));

            _ui->fileBox->setTitle(QString());
            _ui->logBox->setTitle(QString()); // the line "Log" above is its title
            _retranslateShell();

            tabBar->setTabText(0, _ngPost->quickJobName());
            tabBar->setTabToolTip(0, tr("Default %1").arg(_ngPost->quickJobName()));
            tabBar->setTabText(1, _ngPost->folderMonitoringName());
            tabBar->setTabToolTip(1, _ngPost->folderMonitoringName());
            setJobLabel(_jobName);

            _servers->retranslate();


            _quickJobTab->retranslate();
            _autoPostTab->retranslate();
            if (_posts)
                _posts->retranslate();
            _fixIconButtons();
            break;

            // this event is send, if the system, language changes
        default:
            break;
        }
    }
    QMainWindow::changeEvent(event);
}



void MainWindow::onObfucateToggled(bool)
{
    _updatePosterWidgets();
}

void MainWindow::_updatePosterWidgets()
{
    // the Poster is not used when the Articles are obfuscated (random From for each Article)
    // or when a new one is made for each post: the field is disabled and the reason is shown under it
    const bool obfuscated = _ui->obfuscateMsgIdCB->isChecked();
    const bool unique     = _ui->uniqueFromCB->isChecked();
    const bool enabled    = !obfuscated && !unique;
    _ui->fromEdit->setEnabled(enabled);
    _ui->genPoster->setEnabled(enabled);
    _ui->saveFromCB->setEnabled(enabled);
    _ui->uniqueFromCB->setEnabled(!obfuscated);
    if (!_posterHint)
        return;
    if (obfuscated)
        _posterHint->setText(tr("The Poster can't be changed: the obfuscation of the Articles is on (card Privacy, below), "
                                "so each Article is posted with a new random Poster."));
    else if (unique)
        _posterHint->setText(tr("The Poster can't be changed: \"%1\" is on, "
                                "so each post gets a new random Poster.").arg(_ui->uniqueFromCB->text()));
    _posterHint->setVisible(!enabled);
}




void MainWindow::onSetProgressBarRange(int nbArticles)
{
    qDebug() << "MainWindow::onSetProgressBarRange: " << nbArticles;
    _ui->progressBar->setRange(0, nbArticles);
}


void MainWindow::_initServerBox()
{
    _servers = new ServersWidget(_ui->serverBox);
    _ui->serverBox->layout()->addWidget(_servers);
    QList<NntpServerParams*> servers;
    for (NntpServerParams *srv : _ngPost->_nntpServers)
        servers << srv;
    _servers->setServers(servers);
    connect(_servers, &ServersWidget::changed, this, &MainWindow::scheduleAutoSave);
    connect(_servers, &ServersWidget::articleSizeAdvised, this, [this](qint64 size) {
        _ui->articleSizeEdit->setText(QString::number(size));
        updateParams();
        scheduleAutoSave();
    });
    connect(_servers, &ServersWidget::changed, this, &MainWindow::updateFirstSteps);

    // the indexers of the page Search, under the servers
    _indexersBox = new IndexersWidget(_ngPost, _ui->serverBox->parentWidget());
    if (QVBoxLayout *l = qobject_cast<QVBoxLayout *>(_ui->serverBox->parentWidget()->layout()))
        l->addWidget(_indexersBox);
    _indexersBox->setIndexers(_ngPost->_indexers);
    connect(_indexersBox, &IndexersWidget::changed, this, [this](){
        _ngPost->_indexers = _indexersBox->indexers();
        if (_search)
            _search->reloadIndexers();
        scheduleAutoSave();
    });

    // the download programs (SABnzbd, NZBGet) of the page Search, under the indexers
    _downloadersBox = new DownloadersWidget(_ngPost, _ui->serverBox->parentWidget());
    if (QVBoxLayout *l = qobject_cast<QVBoxLayout *>(_ui->serverBox->parentWidget()->layout()))
        l->addWidget(_downloadersBox);
    _downloadersBox->setPrograms(_ngPost->_downloaders);
    connect(_downloadersBox, &DownloadersWidget::changed, this, [this](){
        _ngPost->_downloaders = _downloadersBox->programs();
        if (_search)
            _search->reloadDownloaders();
        if (_afterPostBox)
            _afterPostBox->reloadPrograms();
        scheduleAutoSave();
    });
}


void MainWindow::_initPostingBox()
{
    connect(_ui->shutdownCB,        &QAbstractButton::toggled, this, &MainWindow::onShutdownToggled);
    connect(_ui->saveButton,        &QAbstractButton::clicked, this, &MainWindow::onSaveConfig);
    connect(_ui->diagReportButton,  &QAbstractButton::clicked, this, &MainWindow::onDiagnosticReport);
    _ui->diagReportButton->setToolTip(tr("Save a report of what ngPost did (durations, speeds, errors, anomalies) "
                                         "to analyse a problem. Passwords, usernames and file names are masked."));

    connect(_ui->genPoster,         &QAbstractButton::clicked, this, &MainWindow::onGenPoster);
    connect(_ui->obfuscateMsgIdCB,  &QAbstractButton::toggled, this, &MainWindow::onObfucateToggled);
    connect(_ui->uniqueFromCB,      &QAbstractButton::toggled, this, &MainWindow::onUniqueFromToggled);
    connect(_ui->rarPassCB,         &QAbstractButton::toggled, this, &MainWindow::onRarPassToggled);
    connect(_ui->genPass,           &QAbstractButton::clicked, this, &MainWindow::onArchivePass);
    connect(_ui->autoCompressCB,    &QAbstractButton::toggled, this, &MainWindow::onAutoCompressToggled);
    connect(_ui->rarPassEdit,       &QLineEdit::textChanged,   this, &MainWindow::onRarPassUpdated);

    _ui->fromEdit->setText(_ngPost->xml2txt(_ngPost->_from.c_str()));
    _groupsEdit->setGroups(_ngPost->_grpList);
    // search of newsgroups on the first active server while typing in the newsgroups boxes
    GroupsEdit::setServerProvider([this](NntpServerParams &out) {
        for (const NntpServerParams *srv : _ngPost->_nntpServers)
            if (srv->enabled && !srv->backup)
            {
                out = *srv;
                return true;
            }
        return false;
    });
    // favorite newsgroups (stars), shared by all the newsgroups boxes
    FavoriteGroups::instance()->setGroups(_ngPost->_favoriteGroups);
    connect(FavoriteGroups::instance(), &FavoriteGroups::changed, this, [this]() {
        _ngPost->_favoriteGroups = FavoriteGroups::instance()->groups();
        scheduleAutoSave();
    });
    _groupPolicyCB->setCurrentIndex(qMax(0, _groupPolicyCB->findData(static_cast<int>(_ngPost->_groupPolicy))));
    _ui->uniqueFromCB->setChecked(_ngPost->_genFrom);
    _ui->saveFromCB->setChecked(_ngPost->_saveFrom);

    _ui->rarLengthSB->setValue(static_cast<int>(_ngPost->_lengthPass));
    if (_ngPost->_rarPassFixed.isEmpty())
    {
        _ui->rarPassCB->setChecked(false);
        onRarPassToggled(false);
    }
    else
    {
	// Issue #48 we should set the text first!
        _ui->rarPassEdit->setText(_ngPost->_rarPassFixed);
        _ui->rarPassCB->setChecked(true);
    }

    _ui->autoCompressCB->setChecked(_ngPost->_packAuto);
    _ui->autoCloseCB->setChecked(_ngPost->_autoCloseTabs);

    _ui->obfuscateMsgIdCB->setChecked(_ngPost->_obfuscateArticles);
    _ui->obfuscateFileNameCB->setChecked(_ngPost->_obfuscateFileName);

    _ui->articleSizeEdit->setText(QString::number(_ngPost->articleSize()));
    _ui->articleSizeEdit->setValidator(new QIntValidator(100000, 10000000, _ui->articleSizeEdit));

    _ui->nbRetrySB->setRange(0, 15);
    _ui->nbRetrySB->setValue(NntpArticle::nbMaxTrySending());

    _ui->threadSB->setRange(0, 50);
    _ui->threadSB->setValue(_ngPost->_nbThreads);

    _ui->nzbPathEdit->setText(_ngPost->_nzbPath);
    connect(_ui->nzbPathButton, &QAbstractButton::clicked, this, &MainWindow::onNzbPathClicked);
}

void MainWindow::updateServers()
{
    // The NntpServerParams are updated in place: the connections of an ongoing post keep a reference on them,
    // so they must never be deleted while ngPost is running (the removed ones are kept in _removedServers)
    const QVector<NntpServerParams> servers = _servers->servers();
    QList<NntpServerParams*> &current = _ngPost->_nntpServers;
    int idx = 0;
    for (const NntpServerParams &srv : servers)
    {
        if (idx < current.size())
            *current[idx] = srv;
        else
            current << new NntpServerParams(srv);
        ++idx;
    }
    while (current.size() > idx)
        _ngPost->_removedServers << current.takeLast();
}

void MainWindow::updateParams()
{
    QString from = _ui->fromEdit->text();
    if (!from.isEmpty())
    {
        QRegularExpression email("\\w+@\\w+\\.\\w+");
        if (!email.match(from).hasMatch())
            from += QString("@%1.com").arg(_ngPost->aticleSignature().c_str());
        _ngPost->_from   = _ngPost->escapeXML(from).toStdString();
    }
    _ngPost->_genFrom  = _ui->uniqueFromCB->isChecked();
    _ngPost->_saveFrom = _ui->saveFromCB->isChecked();

    if (_ui->rarPassCB->isChecked())
    {
        _ngPost->_rarPassFixed = _ui->rarPassEdit->text();
        _ngPost->_rarPass      = _ngPost->_rarPassFixed;
    }

    _ngPost->enableAutoPacking(_ui->autoCompressCB->isChecked());
    _ngPost->_autoCloseTabs = _ui->autoCloseCB->isChecked();

    _ngPost->updateGroups(_groupsEdit->groups().join(","));
    _ngPost->_groupPolicy = static_cast<NgPost::GROUP_POLICY>(_groupPolicyCB->currentData().toInt());

    _ngPost->_obfuscateArticles = _ui->obfuscateMsgIdCB->isChecked();
    _ngPost->_obfuscateFileName = _ui->obfuscateFileNameCB->isChecked();

    bool ok = false;
    uint articleSize = _ui->articleSizeEdit->text().toUInt(&ok);
    if (ok)
        NgPost::sArticleSize = articleSize;

    NntpArticle::setNbMaxRetry(static_cast<ushort>(_ui->nbRetrySB->value()));

    _ngPost->_nbThreads = _ui->threadSB->value();
    if (_ngPost->_nbThreads < 1)
        _ngPost->_nbThreads = 1;

    QFileInfo nzbPath(_ui->nzbPathEdit->text());
    if (nzbPath.exists() && nzbPath.isDir() && nzbPath.isWritable())
        _ngPost->_nzbPath = nzbPath.absoluteFilePath();
}

void MainWindow::updateAutoPostingParams()
{
    updateServers();
    updateParams();
    _autoPostTab->udatePostingParams();
}

QString MainWindow::fixedArchivePassword() const
{
    if (_ui->rarPassCB->isChecked())
    {
        QString pass = _ui->rarPassEdit->text();
        if (!pass.isEmpty())
            return pass;
    }
    return QString();
}

PostingWidget *MainWindow::newHiddenQuickPost(const QFileInfoList &files)
{
    PostingWidget *form = new PostingWidget(_ngPost, this, 0);
    form->hide();
    form->init();
    form->setTargets(PostTargets()); // the Settings, not the newsgroups... of the Quick Post page (Auto Posting gives its own)
    for (const QFileInfo &file : files)
        form->addPath(file.absoluteFilePath(), 0, file.isDir());
    return form;
}

void MainWindow::showPostsPage(int postId)
{
    _navButtons[NAV_LIST]->click();
    if (postId >= 0 && _posts)
        _posts->selectPost(postId);
}

PostChecker::Input MainWindow::checkInput(const QFileInfoList &files, bool hasFolder, const QString &nzbFile,
                                          bool passwordChecked, const QString &password, bool watching) const
{
    PostChecker::Input in;
    for (NntpServerParams *srv : _ngPost->_nntpServers)
        if (srv->enabled)
            ++in.nbServers;
    in.hasGroups       = hasGroups();
    in.invalidGroups   = invalidGroups().join(", ");
    in.hasFolder       = hasFolder;
    in.compress        = _ngPost->_doCompress;
    in.rarPath         = _ngPost->_rarPath;
    in.tmpPath         = _ngPost->_tmpPath;
#ifdef Q_OS_WIN
    in.windowsPaths    = true; // Desktop and Documents are often synchronized by OneDrive
#endif
    in.par2            = _ngPost->_doPar2;
    in.par2Path        = _ngPost->_par2Path;
    in.par2Pct         = _ngPost->_par2Pct;
    in.passwordChecked = passwordChecked;
    in.password        = password;
    in.nzbFile         = nzbFile;
    for (const QFileInfo &fi : files)
        in.sourceBytes += NgPost::recursiveSize(fi);
    if (in.compress || in.par2)
    {
        QStorageInfo storage(QFileInfo(in.tmpPath).exists() ? in.tmpPath : QDir::tempPath());
        in.freeBytesTmp = storage.isValid() ? storage.bytesAvailable() : -1;
    }
    in.mediaInfoWanted = _ngPost->_genNfo && _ngPost->_nfoMedia;
    if (in.mediaInfoWanted)
    {
        in.mediaInfoFound = !MediaInfoReader::findProgram(_ngPost->_mediaInfoPath).isEmpty();
        if (watching)
            in.hasMediaFiles = true; // we don't know yet what will arrive
        for (const QFileInfo &fi : files)
        {
            if (fi.isDir())
            {
                QDirIterator it(fi.absoluteFilePath(), QDir::Files|QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
                while (!in.hasMediaFiles && it.hasNext())
                    in.hasMediaFiles = MediaInfoReader::isMediaFile(it.next());
            }
            else
                in.hasMediaFiles = MediaInfoReader::isMediaFile(fi.fileName());
            if (in.hasMediaFiles)
                break;
        }
    }
    return in;
}

bool MainWindow::startPost(const PostRequest &request)
{
    QString why;
    if (!request.isValid(&why))
    {
        logError(tr("Guided Post: nothing started (%1)").arg(why));
        return false;
    }

    // the NFO options are shared by all the posts (the NFO cards of the pages follow)
    _ngPost->_genNfo      = request.genNfo || request.nfoInPost;
    _ngPost->_nfoInPost   = request.nfoInPost;
    _ngPost->_nfoPassword = request.nfoPassword;
    _ngPost->_nfoMedia    = request.nfoMedia;
    emit _ngPost->nfoOptionsChanged();

    if (request.usesAutoPosting())
    {
        _navButtons[NAV_AUTO]->click();
        return _autoPostTab->postRequest(request);
    }

    // one release: a Quick Post form that is not shown (what the user prepared in Quick Post is not touched)
    PostingWidget *form = newHiddenQuickPost();
    form->applyRequest(request);
    int postId = form->startFromRequest();
    form->deleteLater();
    if (postId < 0)
        return false;
    showPostsPage(postId);
    return true;
}




void MainWindow::setJobLabel(const QString &postName)
{
    _jobName = postName;
    if (postName.isEmpty())
        _ui->jobLabel->setText(tr("Ready"));
    else
    {
        QString shown = postName;
        if (shown.endsWith(".nzb", Qt::CaseInsensitive))
            shown.chop(4);
        shown = shown.size() > 28 ? shown.left(26) + QString::fromUtf8("\u2026") : shown;
        _ui->jobLabel->setText(shown);
        _ui->jobLabel->setToolTip(postName);
    }
}






void MainWindow::onGenPoster()
{
    _ui->fromEdit->setText(_ngPost->randomFrom());
}

void MainWindow::onUniqueFromToggled(bool)
{
    _updatePosterWidgets();
}

void MainWindow::onRarPassToggled(bool checked)
{
    _ui->rarPassEdit->setEnabled(checked);
    _ui->rarLengthSB->setEnabled(checked);
    _ui->genPass->setEnabled(checked);
    if (checked)
        onRarPassUpdated(_ui->rarPassEdit->text());
}

void MainWindow::onRarPassUpdated(const QString &fixedPass)
{
    _ngPost->_rarPassFixed = fixedPass;
//    if (!_quickJobTab->isPosting())
        _quickJobTab->setNzbPassword(fixedPass);
}

void MainWindow::onArchivePass()
{
    _ui->rarPassEdit->setText(_ngPost->randomPass(static_cast<uint>(_ui->rarLengthSB->value())));
}

void MainWindow::onAutoCompressToggled(bool checked)
{
    _ngPost->enableAutoPacking(checked);
    _autoPostTab->setPackingAuto(checked, _ngPost->_packAutoKeywords);
    _quickJobTab->setPackingAuto(checked, _ngPost->_packAutoKeywords);
}

void MainWindow::onDebugToggled(bool checked)
{
#ifdef __DEBUG__
    qDebug() << "Debug mode: " << checked;
#endif
    if (checked)
    {
        if (!_ui->debugSB->value())
            _ui->debugSB->setValue(1);
        _ngPost->setDebug(static_cast<ushort>(_ui->debugSB->value()));
    }
    else
        _ngPost->setDebug(0);
    _ui->debugSB->setEnabled(checked);
}

void MainWindow::onDebugValue(int value)
{
    _ngPost->setDebug(static_cast<ushort>(value));
}


void MainWindow::_updateVerifyWidgets()
{
    const bool on = _verifyCB->isChecked();
    for (QWidget *w : std::initializer_list<QWidget*>{_verifyWaitLbl, _verifyWaitSB, _verifyTriesLbl, _verifyTriesSB, _verifyRepostCB})
        w->setEnabled(on);
}

void MainWindow::scheduleAutoSave()
{
    if (_autoSaveReady)
        _autoSaveTimer->start(); // restarted at each change: we save 1 sec after the last one
}

void MainWindow::autoSaveForm(int tab)
{
    if (tab == 0)
        _autoSaveQuickTab = true;
    else if (tab == 1)
        _autoSaveAutoTab = true;
    scheduleAutoSave();
}

void MainWindow::onAutoSave()
{
    _saveConfig(_autoSaveQuickTab, _autoSaveAutoTab);
    _autoSaveQuickTab = false;
    _autoSaveAutoTab  = false;

    // small feedback on the save button
    _ui->saveButton->setText(tr("saved"));
    QTimer::singleShot(1500, this, [this](){ _ui->saveButton->setText(tr("Save now")); });
}

void MainWindow::_saveConfig(bool quickTab, bool autoTab)
{
    updateServers();
    updateParams();
    if (quickTab)
    {
        _quickJobTab->udatePostingParams();
        _ngPost->_quickOptions = _quickJobTab->currentProfile();
        _ngPost->_quickOptionsSet = true;
    }
    if (autoTab)
    {
        _autoPostTab->udatePostingParams();
        _ngPost->_autoOptions = _autoPostTab->currentProfile();
        _ngPost->_autoOptionsSet = true;
    }
    _ngPost->_quickProfile = _quickJobTab->profileName();
    _ngPost->_autoProfile  = _autoPostTab->profileName();
    _ngPost->saveConfig(true);
}

//! small dialog: a text and a list of check boxes (returns the checked state of each, empty if cancelled)
static bool askParts(QWidget *parent, const QString &title, const QString &text,
                     const QList<QPair<QString, bool>> &parts, QList<bool> &checked)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(title);
    QVBoxLayout *v = new QVBoxLayout(&dlg);
    QLabel *lbl = new QLabel(text, &dlg);
    lbl->setWordWrap(true);
    lbl->setMinimumWidth(420);
    v->addWidget(lbl);
    QList<QCheckBox*> boxes;
    for (const auto &p : parts)
    {
        QCheckBox *cb = new QCheckBox(p.first, &dlg);
        cb->setChecked(p.second);
        v->addWidget(cb);
        boxes << cb;
    }
    QDialogButtonBox *bb = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    QObject::connect(bb, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(bb, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    v->addWidget(bb);
    if (dlg.exec() != QDialog::Accepted)
        return false;
    checked.clear();
    for (QCheckBox *cb : boxes)
        checked << cb->isChecked();
    return true;
}

void MainWindow::onExportSettings()
{
    QList<bool> c;
    if (!askParts(this, tr("Export the settings"), tr("What do you want in the file?"),
                  {{tr("The settings of the program and the options of Quick Post and Auto Posting"), true},
                   {tr("The profiles and the favorite newsgroups"), true},
                   {tr("The notifications chosen (not the addresses nor the tokens)"), true},
                   {tr("The servers (host, port, user, connections: never the password)"), false}}, c))
        return;
    SettingsTransfer::ExportOptions o;
    o.general = c[0]; o.profiles = c[1]; o.notifications = c[2]; o.servers = c[3];

    QString path = QFileDialog::getSaveFileName(this, tr("Export the settings"),
                       QString("%1/ngPost_settings_%2.txt").arg(QDir::homePath(), QDateTime::currentDateTime().toString("yyyyMMdd")),
                       tr("Text files (*.txt)"));
    if (path.isEmpty())
        return;
    _saveConfig(true, true); // the file is made from the config: save what is on the screen first
    QString err;
    if (_ngPost->exportSettings(path, o, err))
        QMessageBox::information(this, tr("Export the settings"), tr("Settings exported in:\n%1").arg(path));
    else
        QMessageBox::warning(this, tr("Export the settings"), err);
}

void MainWindow::onImportSettings()
{
    QString path = QFileDialog::getOpenFileName(this, tr("Import the settings"), QDir::homePath(), tr("Text files (*.txt);;All files (*)"));
    if (path.isEmpty())
        return;
    QString err;
    SettingsTransfer::Summary sum;
    SettingsTransfer::ImportOptions all;
    if (!_ngPost->importSettings(path, all, false, sum, err))
    {
        QMessageBox::warning(this, tr("Import the settings"), err);
        return;
    }
    QString text = tr("In the file: %1 settings, %2 notification settings, %3 new profiles (%4 with a name that you have already), %5 new servers (%6 already here).")
            .arg(sum.settings).arg(sum.notifications).arg(sum.profilesNew).arg(sum.profilesSame).arg(sum.serversNew).arg(sum.serversPresent)
            + "\n\n" + tr("What do you want to import? The settings and the notifications replace the ones of this computer; "
                          "the new servers are switched off until you type their password.");
    QList<bool> c;
    if (!askParts(this, tr("Import the settings"), text,
                  {{tr("The settings of the program"), true},
                   {tr("The profiles and the favorite newsgroups"), true},
                   {tr("The notifications chosen"), true},
                   {tr("The servers that are not here yet"), true},
                   {tr("Replace the profiles that have the same name (otherwise they are kept)"), false}}, c))
        return;
    SettingsTransfer::ImportOptions o;
    o.general = c[0]; o.profiles = c[1]; o.notifications = c[2]; o.servers = c[3]; o.replaceProfiles = c[4];
    if (!_ngPost->importSettings(path, o, true, sum, err))
    {
        QMessageBox::warning(this, tr("Import the settings"), err);
        return;
    }
    // the window must not write its old settings over the new config: no more save, then a restart
    _autoSaveTimer->stop();
    _autoSaveReady = false;
    _ngPost->_settingsImported = true;
    QString done = tr("Settings imported (the old config is kept as %1). To use them ngPost must restart.").arg(_ngPost->configFilePath() + ".before-import");
    if (sum.serversNeedPassword > 0)
        done += "\n\n" + tr("%1 new server(s) are switched off: type the password in Servers and switch them on.").arg(sum.serversNeedPassword);
    QMessageBox box(QMessageBox::Information, tr("Import the settings"), done, QMessageBox::NoButton, this);
    QPushButton *now = box.addButton(tr("Restart now"), QMessageBox::AcceptRole);
    box.addButton(tr("Later"), QMessageBox::RejectRole);
    box.exec();
    if (box.clickedButton() == now)
    {
        if (QProcess::startDetached(QCoreApplication::applicationFilePath(), QStringList()))
            close();
        else
            QMessageBox::warning(this, tr("Import the settings"), tr("Can't restart: close ngPost and open it again."));
    }
}

void MainWindow::onDiagnosticReport()
{
    QString defaultPath = QString("%1/ngPost_report_%2.txt").arg(
                QDir::homePath(), QDateTime::currentDateTime().toString("yyyyMMdd_hhmm"));
    QString path = QFileDialog::getSaveFileName(this, tr("Save the diagnostic report"), defaultPath,
                                                tr("Text files (*.txt)"));
    if (path.isEmpty())
        return;

    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        file.write(_diagnosticReport().toUtf8());
        if (file.commit())
        {
            QMessageBox::information(this, tr("Diagnostic report"),
                                     tr("The report has been saved:\n%1\n\nPasswords, usernames and file names are masked.").arg(
                                         QDir::toNativeSeparators(path)));
            return;
        }
    }
    QMessageBox::critical(this, tr("Diagnostic report"), tr("Couldn't write the file %1").arg(QDir::toNativeSeparators(path)));
}

QString MainWindow::_diagnosticReport() const
{
    Diagnostics &diag = Diagnostics::instance();
    // make sure the credentials of the servers are masked
    for (const NntpServerParams *srv : _ngPost->_nntpServers)
    {
        diag.addSecret(QString::fromStdString(srv->pass), "<server password>");
        diag.addSecret(QString::fromStdString(srv->user), "<server user>");
    }
    diag.addSecret(_ngPost->_rarPassFixed, "<fixed archive password>");
    for (const Newznab::Indexer &idx : _ngPost->_indexers)
        diag.addSecret(idx.apiKey, "<api key>");
    for (const Downloader::Program &prog : _ngPost->_downloaders)
    {
        diag.addSecret(prog.apiKey, "<api key>");
        diag.addSecret(prog.password, "<password>");
    }
    if (_ngPost->_urlNzbUpload)
        diag.addSecret(_ngPost->_urlNzbUpload->password(), "<password>");

    QString r;
    QTextStream out(&r);
    auto title = [&out](const QString &t){ out << "\n==== " << t << " ====\n"; };
    auto yesNo = [](bool b){ return b ? "yes" : "no"; };

    out << "ngPost diagnostic report\n"
        << "generated: " << QDateTime::currentDateTime().toString(Qt::ISODate) << "\n"
        << "(passwords, usernames, file names and the home folder are masked)\n";

    title("System");
    out << "program:   " << _ngPost->appName() << " v" << NgPost::versionLabel() << "\n"
        << "OS:        " << QSysInfo::prettyProductName() << " (kernel " << QSysInfo::kernelVersion()
        << ", " << QSysInfo::currentCpuArchitecture() << ")\n"
        << "CPU cores: " << QThread::idealThreadCount() << "\n"
        << "encoding:  " << Yenc::kernels() << "\n"
        << "Qt:        " << qVersion() << "\n"
        << "SSL:       " << PostingJob::sslSupportInfo() << "\n"
        << "log file:  " << diag.mask(diag.logFilePath()) << "\n";

    title("Settings");
    out << "compression: " << yesNo(_ngPost->_doCompress) << ", par2: " << yesNo(_ngPost->_doPar2)
        << ", random name: " << yesNo(_ngPost->_genName) << ", random password: " << yesNo(_ngPost->_genPass)
        << ", keep archives: " << yesNo(_ngPost->_keepRar) << "\n"
        << "RAR_PATH:    " << diag.mask(_ngPost->_rarPath) << "\n"
        << "RAR_EXTRA:   " << (_ngPost->_rarArgs.isEmpty() ? "(default)" : diag.mask(_ngPost->_rarArgs)) << "\n"
        << "RAR_SIZE:    " << _ngPost->_rarSize << " MB, RAR_MAX: " << _ngPost->_rarMax
        << " (limit used: " << yesNo(_ngPost->_useRarMax) << ")\n"
        << "PAR2_PATH:   " << diag.mask(_ngPost->_par2Path) << (_ngPost->useParPar() ? " (ParPar)" : "") << "\n"
        << "PAR2_ARGS:   " << (_ngPost->_par2Args.isEmpty() ? "(default)" : diag.mask(_ngPost->_par2Args))
        << ", PAR2_PCT: " << _ngPost->_par2Pct << "%\n"
        << "threads:     " << _ngPost->_nbThreads << ", article size: " << NgPost::articleSize()
        << ", socket timeout: " << _ngPost->_socketTimeOut / 1000 << " s\n"
        << "obfuscation: articles " << yesNo(_ngPost->_obfuscateArticles)
        << ", file names " << yesNo(_ngPost->_obfuscateFileName) << "\n"
        << "prepare packing: " << yesNo(_ngPost->_preparePacking) << "\n"
        << "speed limit: " << (_ngPost->_limitSpeed ? QString("%1 MB/s").arg(_ngPost->_maxSpeed, 0, 'f', 1) : QString("off"))
        << " (max_speed " << QString::number(_ngPost->_maxSpeed, 'f', 1) << " MB/s)\n";

    title("Servers");
    int nbCons = 0;
    for (const NntpServerParams *srv : _ngPost->_nntpServers)
    {
        out << "- " << srv->host << ":" << srv->port << (srv->useSSL ? " SSL" : "") << ", "
            << srv->nbCons << " connections, " << (srv->enabled ? "enabled" : "disabled")
            << ", auth: " << yesNo(!srv->user.empty()) << "\n";
        if (srv->enabled)
            nbCons += srv->nbCons;
    }
    out << "total connections: " << nbCons << "\n";

    title("Folders and disks");
    auto folder = [&](const QString &name, const QString &path){
        out << name << ": " << (path.isEmpty() ? "(not set)" : diag.mask(path)) << "\n";
        if (path.isEmpty())
            return;
        QFileInfo fi(path);
        QStorageInfo storage(fi.exists() ? path : fi.absolutePath());
        out << "    exists: " << yesNo(fi.exists()) << ", writable: " << yesNo(fi.isWritable());
        if (storage.isValid())
            out << ", free: " << Diagnostics::humanSize(storage.bytesAvailable()) << " / "
                << Diagnostics::humanSize(storage.bytesTotal()) << ", file system: " << storage.fileSystemType();
        out << "\n";
        QString lower = QDir::fromNativeSeparators(path).toLower();
        if (lower.contains("onedrive") || lower.contains("dropbox") || lower.contains("google drive"))
            out << "    WARNING: synced folder (every file written is uploaded by the sync software)\n";
        else if (lower.endsWith("/desktop") || lower.contains("/desktop/"))
            out << "    note: Desktop folder, it may be synced by OneDrive on Windows 11\n";
        if (lower.startsWith("//"))
            out << "    note: network folder\n";
    };
    folder("TMP_DIR", _ngPost->_tmpPath);
    folder("nzbPath", _ngPost->_nzbPath);

    title("Notifications");
    {
        const Notifier::Settings &ns = _ngPost->_notifier.settings();
        auto setOrNot = [](bool b){ return b ? "set" : "not set"; };
        out << "notify when a post is OK: " << yesNo(ns.onSuccess) << ", with errors or stopped: " << yesNo(ns.onErrors)
            << ", " << (ns.allDone ? "one message when all the posts are done" : "one message after each post") << "\n"
            << "system notification: " << yesNo(ns.tray) << " (system tray available: " << yesNo(QSystemTrayIcon::isSystemTrayAvailable())
            << ", shown this session: " << _trayShown << ")\n"
            << "Discord: " << setOrNot(!ns.discord.isEmpty())
            << ", Telegram: " << setOrNot(!ns.telegramToken.isEmpty() && !ns.telegramChat.isEmpty())
            << ", webhook: " << setOrNot(!ns.webhook.isEmpty()) << "\n"
            << "Slack: " << setOrNot(!ns.slack.isEmpty()) << ", ntfy: " << setOrNot(!ns.ntfy.isEmpty()) << ", Gotify: " << setOrNot(ns.hasGotify())
            << ", Pushover: " << setOrNot(ns.hasPushover()) << ", email: " << setOrNot(ns.hasEmail())
            << " (the addresses, tokens and passwords are never written here)\n"
            << "messages sent to the addresses this session: " << _ngPost->_notifier.nbSent() << ", failed: " << _ngPost->_notifier.nbFailed() << "\n"
            << "last failure: " << (_ngPost->_notifier.lastFailure().isEmpty() ? "none" : _ngPost->_notifier.lastFailure()) << "\n";
        if (!ns.isActive())
            out << "WARNING: no notification channel is active, nothing will be notified\n";
    }

    title("Latency (this session)");
    out << LatencyStats::instance().report();

    title("Anomalies (this session)");
    QStringList anomalies = diag.anomalies();
    if (anomalies.isEmpty())
        out << "none\n";
    for (const QString &a : anomalies)
        out << "- " << a << "\n";

    QStringList events = diag.events();
    QStringList errors = events.filter("[ERROR]");
    title(QString("Errors (this session): %1").arg(errors.size()));
    for (int i = qMax(0, errors.size() - 30); i < errors.size(); ++i)
        out << errors.at(i) << "\n";

    title("Events (this session)");
    const int maxEvents = 600;
    if (events.size() > maxEvents)
        out << "(" << events.size() - maxEvents << " older events not shown)\n";
    for (int i = qMax(0, events.size() - maxEvents); i < events.size(); ++i)
        out << events.at(i) << "\n";

    bool closedProperly = true;
    QString previous = diag.previousSessionLog(&closedProperly);
    title("Previous session");
    if (previous.isEmpty())
        out << "(none)\n";
    else
    {
        if (!closedProperly)
            out << "WARNING: the previous session did not end properly (crash or killed)\n";
        QStringList lines = previous.split('\n');
        const int maxLines = 300;
        if (lines.size() > maxLines)
            out << "(" << lines.size() - maxLines << " older lines not shown)\n";
        for (int i = qMax(0, lines.size() - maxLines); i < lines.size(); ++i)
            out << lines.at(i) << "\n";
    }
    out.flush();
    return r;
}

void MainWindow::_watchForAutoSave(QWidget *root, int tab)
{
    // only the signals emitted by a user action (not when the code fills the widgets)
    // the fields that only concern one post (nzb name, archive name and password of a post) are not watched
    // (the check box "Password" is an option of the post, so it is watched)
    static const QStringList perPostFields = {"nzbFileEdit", "nzbPassEdit", "compressNameEdit",
                                              "debugBox", "debugSB"};
    auto changed = [this, tab]() {
        if (tab == 0)
            _autoSaveQuickTab = true;
        else if (tab == 1)
            _autoSaveAutoTab = true;
        scheduleAutoSave();
    };
    for (QLineEdit *w : root->findChildren<QLineEdit*>())
    {
        if (perPostFields.contains(w->objectName()) || qobject_cast<QAbstractSpinBox*>(w->parent()))
            continue;
        connect(w, &QLineEdit::textEdited, this, changed);
        connect(w, &QLineEdit::editingFinished, this, changed); // also after a selection with a "..." button
    }
    for (QCheckBox *w : root->findChildren<QCheckBox*>())
        if (!perPostFields.contains(w->objectName()))
            connect(w, &QAbstractButton::toggled, this, changed);
    for (QSpinBox *w : root->findChildren<QSpinBox*>())
        if (!perPostFields.contains(w->objectName()))
            connect(w, QOverload<int>::of(&QSpinBox::valueChanged), this, changed);
    for (QComboBox *w : root->findChildren<QComboBox*>())
        if (!perPostFields.contains(w->objectName()))
            connect(w, QOverload<int>::of(&QComboBox::currentIndexChanged), this, changed);
}

void MainWindow::onSaveConfig()
{
    _autoSaveTimer->stop();
    updateServers();
    updateParams();
    int currentTabIdx = _ui->postTabWidget->currentIndex();
    if (currentTabIdx == 0)
    {
        _quickJobTab->udatePostingParams();
        _ngPost->_quickOptions = _quickJobTab->currentProfile();
        _ngPost->_quickOptionsSet = true;
    }
    else if (currentTabIdx == 1)
    {
        _autoPostTab->udatePostingParams();
        _ngPost->_autoOptions = _autoPostTab->currentProfile();
        _ngPost->_autoOptionsSet = true;
    }
    _ngPost->_quickProfile = _quickJobTab->profileName();
    _ngPost->_autoProfile  = _autoPostTab->profileName();
    _ngPost->saveConfig();
}





void MainWindow::toBeImplemented()
{
    QMessageBox::information(nullptr, "To be implemented...", "To be implemented...", QMessageBox::Ok);
}

#include <QFileDialog>
void MainWindow::onNzbPathClicked()
{
    QString path = QFileDialog::getExistingDirectory(
                this,
                tr("Select a Folder"),
                _ui->nzbPathEdit->text(),
                QFileDialog::ShowDirsOnly);

    if (!path.isEmpty())
    {
        _ui->nzbPathEdit->setText(path);
        emit _ui->nzbPathEdit->editingFinished();
    }
}

void MainWindow::onLangChanged(const QString &lang)
{
    qDebug() << "Changing lang to " << lang;
    _ngPost->changeLanguage(lang.toLower());
}

void MainWindow::onShutdownToggled(bool checked)
{
    if (checked)
    {
        int res = QMessageBox::question(this,
                                        tr("Automatic Shutdown?"),
                                        QString("%1\n%2").arg(
                                            tr("You're about to schedule the shutdown of the computer once all the current Postings will be finished")).arg(
                                            tr("Are you sure you want to switch off the computer?")),
                                        QMessageBox::Yes,
                                        QMessageBox::No);
        if (res == QMessageBox::Yes)
            _ngPost->_doShutdownWhenDone = checked;
        else
            _ui->shutdownCB->setChecked(false);
    }
    else
        _ngPost->_doShutdownWhenDone = false;
}

void MainWindow::setPauseIcon(bool pause)
{
    _pauseIcon = pause;
    QColor color = _ngPost && _ngPost->isDarkTheme() ? QColor("#d6d6d6") : QColor("#3b3b3b");
    _ui->pauseButton->setIcon(_navIcon(pause ? ":/icons/nav_pause.png" : ":/icons/nav_play.png", color, color));
    _ui->pauseButton->setToolTip(pause ? tr("Pause the uploads") : tr("Resume the uploads"));
}

void MainWindow::onPauseClicked()
{
    if (_ngPost->isPosting())
    {
        if (_ngPost->isPaused())
            _ngPost->resume();
        else
            _ngPost->pause();
    }
}


//========================================================================
// ngPost Deluxe layout: side bar on the left, one page per section on the right
//========================================================================
#include <QStackedWidget>
#include <QButtonGroup>
#include <QPushButton>
#include <QScrollArea>
#include <QGridLayout>
#include <QPainter>
#include <QMenuBar>
#include <QDesktopServices>
#include <QUrl>
#include <QToolTip>

QIcon MainWindow::_navIcon(const QString &path, const QColor &normal, const QColor &checked)
{
    QPixmap src(path);
    auto tint = [&src](const QColor &color) {
        QPixmap pix(src.size());
        pix.fill(Qt::transparent);
        QPainter p(&pix);
        p.drawPixmap(0, 0, src);
        p.setCompositionMode(QPainter::CompositionMode_SourceIn);
        p.fillRect(pix.rect(), color);
        return pix;
    };
    QIcon icon;
    icon.addPixmap(tint(normal),  QIcon::Normal, QIcon::Off);
    icon.addPixmap(tint(checked), QIcon::Normal, QIcon::On);
    icon.addPixmap(tint(checked), QIcon::Active, QIcon::On);
    return icon;
}

QColor MainWindow::_tabNormalColor() const
{
    bool dark = _ngPost && _ngPost->isDarkTheme();
    return dark ? QColor("#d6d6d6") : QColor("#3b3b3b");
}

// black icons of the tabs (quick, auto, new): tinted with the colour of the theme
QIcon MainWindow::_tabIcon(const QString &path) const
{
    QColor c = _tabNormalColor();
    return _navIcon(path, c, c);
}

void MainWindow::_adaptTabIcons()
{
    QTabBar *bar = _ui->postTabWidget->tabBar();
    for (int i = 0; i < bar->count(); ++i)
    {
        QString path = bar->tabData(i).toString();
        if (path.isEmpty())
            continue; // coloured icon of a running / finished post: left as is
        bar->setTabIcon(i, _tabIcon(path));
        if (path == ":/icons/quick.png" && i > 1)
            bar->setTabTextColor(i, _tabNormalColor());
    }
}

static QLabel *newLabel(const QString &objectName, QWidget *parent)
{
    QLabel *lbl = new QLabel(parent);
    lbl->setObjectName(objectName);
    return lbl;
}

void MainWindow::_buildShell()
{
    if (menuBar())
        menuBar()->hide();

    QWidget *central = new QWidget(this);
    QHBoxLayout *rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // ---------- side bar ----------
    QWidget *sideBar = new QWidget(central);
    sideBar->setObjectName("sideBar");
    sideBar->setAttribute(Qt::WA_StyledBackground, true);
    sideBar->setFixedWidth(210);
    QVBoxLayout *side = new QVBoxLayout(sideBar);
    side->setContentsMargins(10, 14, 10, 12);
    side->setSpacing(3);

    QHBoxLayout *brand = new QHBoxLayout();
    brand->setContentsMargins(6, 0, 0, 14);
    brand->setSpacing(10);
    QLabel *logo = new QLabel(sideBar);
    logo->setPixmap(QIcon(":/icons/ngPost.png").pixmap(30, 30));
    QVBoxLayout *brandText = new QVBoxLayout();
    brandText->setSpacing(0);
    QLabel *appTitle = newLabel("appTitle", sideBar);
    appTitle->setText("ngPost Deluxe");
    _appVersion = newLabel("appVersion", sideBar);
    brandText->addWidget(appTitle);
    brandText->addWidget(_appVersion);
    brand->addWidget(logo);
    brand->addLayout(brandText);
    brand->addStretch();
    side->addLayout(brand);

    _nav = new QButtonGroup(this);
    _nav->setExclusive(true);
    for (int i = 0; i < NB_NAV; ++i)
    {
        QPushButton *b = new QPushButton(sideBar);
        b->setObjectName("navButton");
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        b->setIconSize({20, 20});
        b->setMinimumHeight(38);
        side->addWidget(b);
        _nav->addButton(b, i);
        _navButtons[i] = b;
    }
    _navButtons[NAV_QUICK]->setChecked(true);
    {
        QHBoxLayout *bl = new QHBoxLayout(_navButtons[NAV_LIST]);
        bl->setContentsMargins(0, 0, 10, 0);
        bl->addStretch();
        _postsBadge = new QLabel(_navButtons[NAV_LIST]);
        _postsBadge->setObjectName("navBadge");
        _postsBadge->setAttribute(Qt::WA_TransparentForMouseEvents);
        _postsBadge->hide();
        bl->addWidget(_postsBadge);
    }
    {
        QHBoxLayout *bl = new QHBoxLayout(_navButtons[NAV_SEARCH]);
        bl->setContentsMargins(0, 0, 10, 0);
        bl->addStretch();
        _searchBadge = new QLabel(_navButtons[NAV_SEARCH]);
        _searchBadge->setObjectName("navBadge");
        _searchBadge->setAttribute(Qt::WA_TransparentForMouseEvents);
        _searchBadge->hide();
        bl->addWidget(_searchBadge);
    }
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
    connect(_nav, QOverload<int>::of(&QButtonGroup::buttonClicked), this, &MainWindow::onNavClicked);
#else
    connect(_nav, &QButtonGroup::idClicked, this, &MainWindow::onNavClicked);
#endif

    side->addStretch();

    _updateButton = new QPushButton(sideBar);
    _updateButton->setObjectName("updateLink");
    _updateButton->setCursor(Qt::PointingHandCursor);
    _updateButton->setMinimumHeight(34);
    _updateButton->hide();
    connect(_updateButton, &QAbstractButton::clicked, this, [this](){ QDesktopServices::openUrl(QUrl(_updateUrl)); });
    side->addWidget(_updateButton);

    _searchButton = new QPushButton(sideBar);
    _searchButton->setObjectName("navButton");
    _searchButton->setCursor(Qt::PointingHandCursor);
    _searchButton->setIconSize({20, 20});
    _searchButton->setMinimumHeight(38);
    connect(_searchButton, &QAbstractButton::clicked, this, &MainWindow::_openQuickSearch);
    side->addWidget(_searchButton);

    _themeButton = new QPushButton(sideBar);
    _themeButton->setObjectName("navButton");
    _themeButton->setCursor(Qt::PointingHandCursor);
    _themeButton->setIconSize({20, 20});
    _themeButton->setMinimumHeight(38);
    connect(_themeButton, &QAbstractButton::clicked, this, &MainWindow::onThemeButtonClicked);
    side->addWidget(_themeButton);

    _aboutButton = new QPushButton(sideBar);
    _aboutButton->setObjectName("navButton");
    _aboutButton->setCursor(Qt::PointingHandCursor);
    _aboutButton->setIconSize({20, 20});
    _aboutButton->setMinimumHeight(38);
    connect(_aboutButton, &QAbstractButton::clicked, this, [this](){ if (_ngPost) _ngPost->onAboutClicked(); });
    side->addWidget(_aboutButton);

    rootLayout->addWidget(sideBar);

    // ---------- right side: pages + upload bar ----------
    QWidget *right = new QWidget(central);
    QVBoxLayout *rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    _pages = new QStackedWidget(right);
    rightLayout->addWidget(_pages, 1);

    // page 0: posts (Quick Posts tabs + Auto Posting + log)
    QWidget *postsPage = new QWidget(_pages);
    QVBoxLayout *postsLayout = new QVBoxLayout(postsPage);
    postsLayout->setContentsMargins(24, 18, 24, 12);
    postsLayout->setSpacing(10);
    _postsTitle = newLabel("pageTitle", postsPage);
    postsLayout->addWidget(_postsTitle);
    // what is missing before a first post: shown on both Quick Post and Auto Posting, hidden when a server and a newsgroup are set
    _firstSteps = new QFrame(postsPage);
    _firstSteps->setObjectName("firstSteps");
    QHBoxLayout *fsl = new QHBoxLayout(_firstSteps);
    fsl->setContentsMargins(12, 8, 12, 8);
    _firstStepsText = new QLabel(_firstSteps);
    _firstStepsText->setWordWrap(true);
    _firstStepsText->setTextFormat(Qt::RichText);
    _firstStepsButton = new QPushButton(_firstSteps);
    _firstStepsButton->setCursor(Qt::PointingHandCursor);
    fsl->addWidget(_firstStepsText, 1);
    fsl->addWidget(_firstStepsButton);
    _firstSteps->hide();
    connect(_firstStepsButton, &QAbstractButton::clicked, this, [this](){
        if (_firstStepsAction == 0)
            showServersPage();
        else if (_firstStepsAction == 1)
            showSettingsPage(CAT_POST);
    });
    postsLayout->addWidget(_firstSteps);
    _ui->fileBox->setTitle(QString());
    _ui->fileBox->setObjectName("plainBox"); // the cards are inside the posts
    _ui->fileBox->layout()->setContentsMargins(0, 0, 0, 0);
    _ui->postSplitter->setParent(postsPage);
    _ui->postSplitter->setOrientation(Qt::Vertical); // the post takes the whole width, the log below
    _ui->postSplitter->setHandleWidth(10);
    postsLayout->addWidget(_ui->postSplitter, 1);
    _pages->addWidget(postsPage);

    // page 1: servers
    QWidget *serversPage = new QWidget(_pages);
    QVBoxLayout *serversLayout = new QVBoxLayout(serversPage);
    serversLayout->setContentsMargins(24, 18, 24, 18);
    serversLayout->setSpacing(4);
    _serversTitle    = newLabel("pageTitle", serversPage);
    _serversSubtitle = newLabel("pageSubtitle", serversPage);
    serversLayout->addWidget(_serversTitle);
    serversLayout->addWidget(_serversSubtitle);
    serversLayout->addSpacing(10);
    // the servers, then the indexers and the download programs of the page Search (added in _initServerBox):
    // in a scroll area, so that nothing is squeezed when the window is small
    QScrollArea *serversScroll = new QScrollArea(serversPage);
    serversScroll->setWidgetResizable(true);
    serversScroll->setFrameShape(QFrame::NoFrame);
    QWidget *serversInner = new QWidget(serversScroll);
    serversInner->setObjectName("pageContent");
    QVBoxLayout *innerLayout = new QVBoxLayout(serversInner);
    innerLayout->setContentsMargins(0, 0, 0, 0);
    innerLayout->setSpacing(10);
    _ui->serverBox->setParent(serversInner);
    _ui->serverBox->setTitle(QString());
    _ui->serverBox->setObjectName("plainBox");
    _ui->serverBox->setMinimumHeight(220);
    innerLayout->addWidget(_ui->serverBox, 1);
    serversScroll->setWidget(serversInner);
    serversLayout->addWidget(serversScroll, 1);
    _pages->addWidget(serversPage);

    // page 2: settings (the widgets of the old "Parameters" box, grouped in cards)
    _pages->addWidget(_buildSettingsPage());

    // page 3: history of the uploads (created in init, it needs NgPost)
    _pages->addWidget(new QWidget(_pages));

    // upload bar always visible at the bottom
    _ui->uploadFrame->setParent(right);
    _ui->uploadFrame->setObjectName("uploadFrame");
    _ui->uploadFrame->setAttribute(Qt::WA_StyledBackground, true);
    _ui->uploadFrame->setFrameShape(QFrame::NoFrame);
    _ui->uploadFrame->layout()->setContentsMargins(24, 8, 24, 8);
    _ui->uploadFrame->layout()->setSpacing(12);
    _ui->jobLabel->setObjectName("jobLabel");
    _ui->jobLabel->setMinimumWidth(110);
    _ui->pauseButton->setObjectName("iconButton");
    _ui->pauseButton->setIconSize({16, 16});
    _ui->pauseButton->setFixedSize(34, 30);
    _ui->uploadLbl->setObjectName("hint");
    rightLayout->addWidget(_ui->uploadFrame);

    rootLayout->addWidget(right, 1);

    // the old containers (splitters, Parameters box) are not used anymore
    _ui->postingBox->hide();
    _ui->postingBox->setParent(_pages->widget(PAGE_SETTINGS));
    setCentralWidget(central); // deletes the old central widget (vSplitter, hSplitter...)
}

QFrame *MainWindow::_card(const QString &key, QGridLayout *&grid)
{
    QFrame *card = new QFrame();
    card->setObjectName("card");
    card->setAttribute(Qt::WA_StyledBackground, true);
    QVBoxLayout *v = new QVBoxLayout(card);
    v->setContentsMargins(18, 14, 18, 16);
    v->setSpacing(10);
    QLabel *title = newLabel("cardTitle", card);
    _cardTitles.insert(key, title);
    v->addWidget(title);
    grid = new QGridLayout();
    grid->setHorizontalSpacing(10);
    grid->setVerticalSpacing(8);
    v->addLayout(grid);
    return card;
}

QWidget *MainWindow::_buildSettingsPage()
{
    QWidget *content = new QWidget();
    content->setObjectName("pageContent");

    QVBoxLayout *page = new QVBoxLayout(content);
    page->setContentsMargins(24, 18, 24, 18);
    page->setSpacing(4);
    _settingsTitle    = newLabel("pageTitle", content);
    _settingsSubtitle = newLabel("pageSubtitle", content);
    page->addWidget(_settingsTitle);
    page->addWidget(_settingsSubtitle);
    page->addSpacing(10);

    // the settings are in categories: the list of the categories on the left, one page for each on the right
    QHBoxLayout *body = new QHBoxLayout();
    body->setSpacing(20);
    QVBoxLayout *catCol = new QVBoxLayout();
    catCol->setSpacing(2);
    QButtonGroup *catGroup = new QButtonGroup(this);
    _settingsStack = new QStackedWidget(content);
    QVBoxLayout *pages[NB_CATS];
    for (int i = 0; i < NB_CATS; ++i)
    {
        _settingsCats[i] = new QPushButton(content);
        _settingsCats[i]->setObjectName("settingsCat");
        _settingsCats[i]->setCheckable(true);
        _settingsCats[i]->setCursor(Qt::PointingHandCursor);
        _settingsCats[i]->setFixedWidth(190);
        catGroup->addButton(_settingsCats[i], i);
        catCol->addWidget(_settingsCats[i]);

        QScrollArea *scroll = new QScrollArea();
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        QWidget *inner = new QWidget();
        inner->setObjectName("pageContent");
        QHBoxLayout *wrap = new QHBoxLayout(inner);   // the cards are not wider than 760 px, whatever the size of the window
        wrap->setContentsMargins(0, 0, 8, 0);
        QWidget *column = new QWidget(inner);
        column->setMaximumWidth(760);
        pages[i] = new QVBoxLayout(column);
        pages[i]->setContentsMargins(0, 0, 0, 0);
        pages[i]->setSpacing(16);
        pages[i]->addStretch();
        wrap->addWidget(column, 100);
        wrap->addStretch(1);
        scroll->setWidget(inner);
        _settingsStack->addWidget(scroll);
    }
    _settingsCats[CAT_GENERAL]->setChecked(true);
    connect(catGroup, QOverload<int>::of(&QButtonGroup::buttonClicked), this, [this](int idx){ _settingsStack->setCurrentIndex(idx); });
    catCol->addStretch();
    body->addLayout(catCol);
    body->addWidget(_settingsStack, 1);
    page->addLayout(body, 1);
    // a card goes at the end of the page of its category (before the stretch)
    auto put = [&pages](int cat, QWidget *card) { pages[cat]->insertWidget(pages[cat]->count() - 1, card); };

    QGridLayout *g = nullptr;
    auto hbox = [](std::initializer_list<QWidget*> widgets, bool stretch = true) {
        QHBoxLayout *h = new QHBoxLayout();
        h->setSpacing(8);
        for (QWidget *w : widgets)
            h->addWidget(w);
        if (stretch)
            h->addStretch();
        return h;
    };

    // poster
    QFrame *poster = _card("poster", g);
    g->addWidget(_ui->fromLbl, 0, 0);
    g->addLayout(hbox({_ui->fromEdit, _ui->genPoster}, false), 0, 1);
    g->addLayout(hbox({_ui->saveFromCB, _ui->uniqueFromCB}), 1, 1);
    _posterHint = newLabel("hint", poster);
    _posterHint->setWordWrap(true);
    g->addWidget(_posterHint, 2, 1);
    g->setColumnStretch(1, 1);
    put(CAT_POST, poster);

    // archives
    QFrame *archives = _card("archives", g);
    g->addWidget(_ui->rarPassCB, 0, 0);
    g->addLayout(hbox({_ui->rarPassEdit, _ui->rarLengthSB, _ui->genPass}, false), 0, 1);
    g->addWidget(_ui->autoCompressCB, 1, 0, 1, 2);
    g->setColumnStretch(1, 1);
    put(CAT_POST, archives);

    // newsgroups
    QFrame *groups = _card("groups", g);
    _ui->groupsLbl->hide();
    _ui->groupsEdit->hide(); // replaced by the chips
    _groupsEdit = new GroupsEdit(groups);
    _groupPolicyCB = new QComboBox(groups);
    _groupPolicyCB->setObjectName("groupPolicyCB");
    _groupPolicyCB->addItem(QString(), static_cast<int>(NgPost::GROUP_POLICY::ALL));
    _groupPolicyCB->addItem(QString(), static_cast<int>(NgPost::GROUP_POLICY::EACH_POST));
    _groupPolicyCB->addItem(QString(), static_cast<int>(NgPost::GROUP_POLICY::EACH_FILE));
    g->addWidget(_groupsEdit, 0, 0);
    g->addWidget(_groupPolicyCB, 1, 0);
    _retranslateGroups();
    connect(_groupsEdit,    &GroupsEdit::changed, this, &MainWindow::scheduleAutoSave);
    connect(_groupsEdit,    &GroupsEdit::changed, this, &MainWindow::updateFirstSteps);
    connect(_groupPolicyCB, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::scheduleAutoSave);
    put(CAT_POST, groups);

    // upload
    QFrame *upload = _card("upload", g);
    g->addWidget(_ui->articleSizeLbl, 0, 0);
    g->addWidget(_ui->articleSizeEdit, 0, 1);
    g->addWidget(_ui->nbRetryLbl, 1, 0);
    g->addWidget(_ui->nbRetrySB, 1, 1);
    g->addWidget(_ui->threadLbl, 2, 0);
    g->addWidget(_ui->threadSB, 2, 1);
    g->addWidget(_ui->autoCloseCB, 3, 0, 1, 3);
    g->addWidget(_ui->shutdownCB, 4, 0, 1, 3);
    _limitSpeedCB = new QCheckBox(upload);
    _limitSpeedCB->setObjectName("limitSpeedCB");
    _maxSpeedSB = new QDoubleSpinBox(upload);
    _maxSpeedSB->setObjectName("maxSpeedSB");
    _maxSpeedSB->setDecimals(1);
    _maxSpeedSB->setRange(0.1, 10000.);
    _maxSpeedSB->setSingleStep(0.5);
    _maxSpeedSB->setMinimumWidth(110);
    _limitSpeedHint = newLabel("hint", upload);
    _limitSpeedHint->setWordWrap(true);
    g->addWidget(_limitSpeedCB, 5, 0);
    g->addWidget(_maxSpeedSB, 5, 1);
    g->addWidget(_limitSpeedHint, 6, 0, 1, 3);
    _ui->articleSizeEdit->setMaximumWidth(110);
    _ui->nbRetrySB->setMinimumWidth(80);
    _ui->threadSB->setMinimumWidth(80);
    g->setColumnStretch(2, 1);
    put(CAT_POST, upload);

    // nzb
    QFrame *nzb = _card("nzb", g);
    g->addWidget(_ui->nzbPathLbl, 0, 0);
    g->addLayout(hbox({_ui->nzbPathEdit, _ui->nzbPathButton}, false), 0, 1);
    _genSfvCB = new QCheckBox(nzb);
    _genSfvCB->setObjectName("genSfvCB");
    g->addWidget(_genSfvCB, 1, 0, 1, 2);
    g->setColumnStretch(1, 1);
    _ui->nzbPathEdit->setMaximumWidth(QWIDGETSIZE_MAX);
    put(CAT_NZB, nzb);

    // after the post: where the NZB goes once the post is complete
    QFrame *after = _card("afterpost", g);
    _afterPostBox = new AfterPostWidget(_ngPost, after);
    g->addWidget(_afterPostBox, 0, 0);
    connect(_afterPostBox, &AfterPostWidget::changed, this, [this](){ scheduleAutoSave(); });
    put(CAT_NZB, after);

    // privacy
    QFrame *privacy = _card("privacy", g);
    g->addWidget(_ui->obfuscateMsgIdCB, 0, 0);
    g->addWidget(_ui->obfuscateFileNameCB, 1, 0);
    put(CAT_POST, privacy);

    // verification of the Articles once a post is uploaded
    QFrame *verify = _card("verify", g);
    _verifyCB       = new QCheckBox(verify);
    _verifyCB->setObjectName("verifyCB");
    _verifyWaitLbl  = new QLabel(verify);
    _verifyWaitSB   = new QSpinBox(verify);
    _verifyWaitSB->setObjectName("verifyWaitSB");
    _verifyWaitSB->setRange(0, 3600);
    _verifyWaitSB->setMinimumWidth(80);
    _verifyTriesLbl = new QLabel(verify);
    _verifyTriesSB  = new QSpinBox(verify);
    _verifyTriesSB->setObjectName("verifyTriesSB");
    _verifyTriesSB->setRange(1, 10);
    _verifyTriesSB->setMinimumWidth(80);
    _verifyRepostCB = new QCheckBox(verify);
    _verifyRepostCB->setObjectName("verifyRepostCB");
    _verifyHint = newLabel("hint", verify);
    _verifyHint->setWordWrap(true);
    g->addWidget(_verifyCB, 0, 0, 1, 3);
    g->addWidget(_verifyWaitLbl, 1, 0);
    g->addWidget(_verifyWaitSB, 1, 1);
    g->addWidget(_verifyTriesLbl, 2, 0);
    g->addWidget(_verifyTriesSB, 2, 1);
    g->addWidget(_verifyRepostCB, 3, 0, 1, 3);
    g->addWidget(_verifyHint, 4, 0, 1, 3);
    g->setColumnStretch(2, 1);
    put(CAT_POST, verify);

    // history of the uploads
    QFrame *history = _card("history", g);
    _historyCB = new QCheckBox(history);
    _historyCB->setObjectName("historyCB");
    _historyPathEdit = new QLineEdit(history);
    _historyPathEdit->setObjectName("historyPathEdit");
    _historyPathEdit->setReadOnly(true);
    _historyPathButton = new QPushButton(" ... ", history);
    _historyHint = newLabel("hint", history);
    _historyHint->setWordWrap(true);
    g->addWidget(_historyCB, 0, 0, 1, 2);
    g->addLayout(hbox({_historyPathEdit, _historyPathButton}, false), 1, 0, 1, 2);
    g->addWidget(_historyHint, 2, 0, 1, 2);
    _duplicatesCB = new QCheckBox(history);
    _duplicatesCB->setObjectName("duplicatesCB");
    g->addWidget(_duplicatesCB, 3, 0, 1, 2);
    _searchHistoryCB = new QCheckBox(history);
    _searchHistoryCB->setObjectName("searchHistoryCB");
    _searchHistoryClearButton = new QPushButton(history);
    _searchHistoryClearButton->setObjectName("searchHistoryClearButton");
    _searchHistoryClearButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    g->addWidget(_searchHistoryCB, 4, 0, 1, 2);
    g->addWidget(_searchHistoryClearButton, 5, 0, 1, 2, Qt::AlignLeft);
    g->setColumnStretch(1, 1);
    put(CAT_HISTORY, history);

    // availability of the old posts
    QFrame *avail = _card("availability", g);
    _checkOldCB = new QCheckBox(avail);
    _checkOldCB->setObjectName("checkOldCB");
    _checkOldDaysLbl = new QLabel(avail);
    _checkOldDaysSB  = new QSpinBox(avail);
    _checkOldDaysSB->setObjectName("checkOldDaysSB");
    _checkOldDaysSB->setRange(1, 365);
    _checkOldDaysSB->setMinimumWidth(80);
    _checkOldSampleLbl = new QLabel(avail);
    _checkOldSampleSB  = new QSpinBox(avail);
    _checkOldSampleSB->setObjectName("checkOldSampleSB");
    _checkOldSampleSB->setRange(0, 100000);
    _checkOldSampleSB->setSingleStep(50);
    _checkOldSampleSB->setMinimumWidth(80);
    _checkOldNowButton = new QPushButton(avail);
    _checkOldNowButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    _checkOldStatus = newLabel("hint", avail);
    _checkOldStatus->setWordWrap(true);
    _checkOldHint = newLabel("hint", avail);
    _checkOldHint->setWordWrap(true);
    g->addWidget(_checkOldCB, 0, 0, 1, 3);
    g->addWidget(_checkOldDaysLbl, 1, 0);
    g->addWidget(_checkOldDaysSB, 1, 1);
    g->addWidget(_checkOldSampleLbl, 2, 0);
    g->addWidget(_checkOldSampleSB, 2, 1);
    g->addWidget(_checkOldHint, 3, 0, 1, 3);
    {
        QHBoxLayout *row = new QHBoxLayout;
        row->addWidget(_checkOldNowButton);
        row->addWidget(_checkOldStatus, 1);
        g->addLayout(row, 4, 0, 1, 3);
    }
    g->setColumnStretch(2, 1);
    put(CAT_HISTORY, avail);


    // notifications
    QFrame *notif = _card("notify", g);
    _notifyOkCB    = new QCheckBox(notif);
    _notifyErrCB   = new QCheckBox(notif);
    _notifyTrayCB  = new QCheckBox(notif);
    _notifyWhenLbl = new QLabel(notif);
    _notifyWhenCB  = new QComboBox(notif);
    _notifyWhenCB->addItems({QString(), QString()}); // texts set in retranslate()
    _notifyDiscordLbl = new QLabel(notif);
    _notifyTgTokenLbl = new QLabel(notif);
    _notifyTgChatLbl  = new QLabel(notif);
    _notifyWebhookLbl = new QLabel(notif);
    for (QLineEdit **e : {&_notifyDiscordEdit, &_notifyTgTokenEdit, &_notifyTgChatEdit, &_notifyWebhookEdit})
    {
        *e = new QLineEdit(notif);
        (*e)->setEchoMode(QLineEdit::Password); // addresses and tokens are secrets, like the passwords
    }
    _notifyTestButton = new QPushButton(notif);
    _notifyHint = newLabel("hint", notif);
    _notifyHint->setWordWrap(true);
    _notifyWhatLbl  = new QLabel(notif);
    _notifyWhereLbl = new QLabel(notif);
    for (QLabel *l : {_notifyWhatLbl, _notifyWhereLbl})
    {
        QFont f = l->font();
        f.setBold(true);
        l->setFont(f);
    }
    // what is notified, then where the message goes
    g->addWidget(_notifyWhatLbl, 0, 0, 1, 2);
    g->addWidget(_notifyOkCB, 1, 0, 1, 2);
    g->addWidget(_notifyErrCB, 2, 0, 1, 2);
    g->addWidget(_notifyWhenLbl, 3, 0);
    g->addWidget(_notifyWhenCB, 3, 1);
    g->addWidget(_notifyWhereLbl, 4, 0, 1, 2);
    g->addWidget(_notifyTrayCB, 5, 0, 1, 2);
    g->addWidget(_notifyDiscordLbl, 6, 0);
    g->addWidget(_notifyDiscordEdit, 6, 1);
    g->addWidget(_notifyTgTokenLbl, 7, 0);
    g->addWidget(_notifyTgTokenEdit, 7, 1);
    g->addWidget(_notifyTgChatLbl, 8, 0);
    g->addWidget(_notifyTgChatEdit, 8, 1);
    g->addWidget(_notifyWebhookLbl, 9, 0);
    g->addWidget(_notifyWebhookEdit, 9, 1);
    g->addWidget(_notifyTestButton, 10, 0, 1, 2);
    g->addWidget(_notifyHint, 11, 0, 1, 2);
    g->setColumnStretch(1, 1);
    put(CAT_NOTIFY, notif);

    // more channels
    QFrame *more = _card("notify_more", g);
    for (int i = 0; i < 7; ++i)
    {
        _notifyMoreLbls[i]  = new QLabel(more);
        _notifyMoreEdits[i] = new QLineEdit(more);
        _notifyMoreEdits[i]->setEchoMode(QLineEdit::Password);
        g->addWidget(_notifyMoreLbls[i], i, 0);
        g->addWidget(_notifyMoreEdits[i], i, 1);
    }
    g->setColumnStretch(1, 1);
    put(CAT_NOTIFY, more);

    // email
    QFrame *email = _card("notify_email", g);
    for (QLabel **l : {&_emailLbls[0], &_emailLbls[1], &_emailLbls[2], &_emailLbls[3], &_emailLbls[4], &_emailLbls[5], &_emailLbls[6]})
        *l = new QLabel(email);
    _emailHostEdit = new QLineEdit(email);
    _emailPortSB   = new QSpinBox(email);
    _emailPortSB->setRange(1, 65535);
    _emailPortSB->setValue(587);
    _emailSecurityCB = new QComboBox(email);
    _emailSecurityCB->addItems({QString(), QString(), QString()}); // texts set in retranslate()
    _emailUserEdit = new QLineEdit(email);
    _emailPassEdit = new QLineEdit(email);
    _emailPassEdit->setEchoMode(QLineEdit::Password);
    _emailFromEdit = new QLineEdit(email);
    _emailToEdit   = new QLineEdit(email);
    _emailHint = newLabel("hint", email);
    _emailHint->setWordWrap(true);
    QWidget *emailFields[7] = {_emailHostEdit, _emailPortSB, _emailSecurityCB, _emailUserEdit, _emailPassEdit, _emailFromEdit, _emailToEdit};
    for (int i = 0; i < 7; ++i)
    {
        g->addWidget(_emailLbls[i], i, 0);
        g->addWidget(emailFields[i], i, 1);
    }
    g->addWidget(_emailHint, 7, 0, 1, 2);
    g->setColumnStretch(1, 1);
    put(CAT_NOTIFY, email);

    // queue of the posts
    QFrame *queue = _card("queue", g);
    _queueCB = new QCheckBox(queue);
    _queueCB->setObjectName("queueCB");
    _queueHint = newLabel("hint", queue);
    _queueHint->setWordWrap(true);
    g->addWidget(_queueCB, 0, 0);
    g->addWidget(_queueHint, 1, 0);
    g->setColumnStretch(0, 1);
    put(CAT_HISTORY, queue);

    // export and import of the settings
    QFrame *transfer = _card("transfer", g);
    _exportSettingsButton = new QPushButton(transfer);
    _importSettingsButton = new QPushButton(transfer);
    _transferHint = newLabel("hint", transfer);
    _transferHint->setWordWrap(true);
    g->addLayout(hbox({_exportSettingsButton, _importSettingsButton}, true), 0, 0);
    g->addWidget(_transferHint, 1, 0);
    g->setColumnStretch(0, 1);
    put(CAT_HISTORY, transfer);

    // interface
    QFrame *gui = _card("interface", g);
    _themeLbl = new QLabel(gui);
    _themeCB  = new QComboBox(gui);
    _themeCB->setObjectName("themeCB");
    _themeCB->addItems({QString(), QString(), QString()});
    _themeCB->setMinimumWidth(140);
    _ui->langCB->setMinimumWidth(140);
    _autoSaveHint = newLabel("hint", gui);
    _autoSaveHint->setWordWrap(true);
    g->addWidget(_ui->langLbl, 0, 0);
    g->addWidget(_ui->langCB, 0, 1);
    g->addWidget(_themeLbl, 1, 0);
    g->addWidget(_themeCB, 1, 1);
    _updateCheckCB = new QCheckBox(gui);
    g->addWidget(_updateCheckCB, 2, 0, 1, 3);
    _homeStartCB = new QCheckBox(gui);
    g->addWidget(_homeStartCB, 3, 0, 1, 3);
    _reduceAnimCB = new QCheckBox(gui);
    g->addWidget(_reduceAnimCB, 6, 0, 1, 3);
    _trayIconCB = new QCheckBox(gui);
    g->addWidget(_trayIconCB, 4, 0, 1, 3);
    _trayOnCloseCB = new QCheckBox(gui);
    g->addWidget(_trayOnCloseCB, 5, 0, 1, 3);
    g->setColumnStretch(2, 1);
    _autoSaveHint->setParent(content);
    _autoSaveHint->setMaximumWidth(190);
    catCol->insertSpacing(catCol->count() - 1, 16);
    catCol->insertWidget(catCol->count() - 1, _autoSaveHint);
    catCol->insertLayout(catCol->count() - 1, hbox({_ui->saveButton}));
    put(CAT_GENERAL, gui);

    // support of the project (Ko-fi page opened in the browser)
    QFrame *support = _card("support", g);
    _supportHint = newLabel("hint", support);
    _supportHint->setWordWrap(true);
    _supportButton = new QPushButton(support);
    _supportButton->setObjectName("supportButton");
    _supportButton->setCursor(Qt::PointingHandCursor);
    connect(_supportButton, &QAbstractButton::clicked, this, [](){ QDesktopServices::openUrl(QUrl(NgPost::supportUrl())); });
    g->addWidget(_supportHint, 0, 0, 1, 2);
    g->addLayout(hbox({_supportButton}), 1, 0, 1, 2);
    put(CAT_GENERAL, support);

    return content;
}

void MainWindow::_retranslateShell()
{
    if (!_pages)
        return;
    // same names as the tabs
    _searchButton->setText(tr("Go to...   Ctrl+K"));
    _navButtons[NAV_HOME]->setText(tr("Home"));
    if (_home)
        _home->retranslate();
    _navButtons[NAV_GUIDED]->setText(tr("Guided Post"));
    if (_guided)
        _guided->retranslate();
    _navButtons[NAV_QUICK]->setText(_ngPost ? _ngPost->quickJobName() : tr("Quick Post"));
    _navButtons[NAV_AUTO]->setText(_ngPost ? _ngPost->folderMonitoringName() : tr("Auto Posting"));
    _navButtons[NAV_LIST]->setText(PostsWidget::tr("Posts")); // same name as the title of the page (Settings has a category "Posts" too)
    _ui->autoCloseCB->setText(PostsWidget::tr("Remove from the page Posts the posts finished without errors")); // was "Auto Close Tabs"
    _navButtons[NAV_SEARCH]->setText(tr("Search"));
    _navButtons[NAV_NZB]->setText(tr("NZB tools"));
    _navButtons[NAV_SERVERS]->setText(tr("Servers"));
    if (_search)
        _search->retranslate();
    if (_nzbTools)
        _nzbTools->retranslate();
    if (_indexersBox)
        _indexersBox->retranslate();
    if (_downloadersBox)
        _downloadersBox->retranslate();
    _navButtons[NAV_SETTINGS]->setText(tr("Settings"));
    _aboutButton->setText(tr("About"));
    _updateThemeButton();

    _postsTitle->setText(_navButtons[NAV_AUTO]->isChecked() ? _navButtons[NAV_AUTO]->text() : _navButtons[NAV_QUICK]->text());
    _serversTitle->setText(tr("Servers"));
    _serversSubtitle->setText(tr("The posts are uploaded on all the enabled servers. Test a server before using it."));
    _settingsTitle->setText(tr("Settings"));
    _settingsSubtitle->setText(tr("Default parameters of the posts and of the application."));
    _settingsCats[0]->setText(tr("General"));
    _settingsCats[1]->setText(tr("Posts"));
    _settingsCats[2]->setText(tr("NZB files"));
    _settingsCats[3]->setText(tr("Notifications"));
    _settingsCats[4]->setText(tr("History and queue"));
    _reduceAnimCB->setText(tr("Reduce animations"));
    _reduceAnimCB->setToolTip(tr("No fade between the pages and no animation of the quick search."));
    _trayIconCB->setText(tr("Show an icon in the notification area (menu, speed, Pause all)"));
    _trayOnCloseCB->setText(tr("When the window is closed, keep running in the notification area"));
    _trayOnCloseCB->setToolTip(tr("The posts go on. To quit, right click the icon and choose Quit."));
    _homeStartCB->setText(tr("Always start on the Home"));
    _homeStartCB->setToolTip(tr("When it is off, the program starts on the page Posts."));
    _updateCheckCB->setText(tr("Look for a new version when the program starts"));
    _updateCheckCB->setToolTip(tr("Once a day, asks GitHub (it only sees your IP address) whether a newer release exists, and tells you. "
                                  "Nothing is downloaded or installed."));
    if (_updateButton && !_updateVersion.isEmpty())
        _updateButton->setText(tr("Version %1 available").arg(_updateVersion));
    updateFirstSteps();

    _cardTitles["poster"]->setText(tr("Poster"));
    _updatePosterWidgets();
    _cardTitles["archives"]->setText(tr("Archives and password"));
    _cardTitles["groups"]->setText(tr("Newsgroups"));
    _retranslateGroups();
    _cardTitles["upload"]->setText(tr("Upload"));
    _cardTitles["nzb"]->setText(tr("NZB files"));
    _cardTitles["afterpost"]->setText(tr("After the post"));
    if (_afterPostBox)
        _afterPostBox->retranslate();
    _cardTitles["privacy"]->setText(tr("Privacy"));
    _cardTitles["verify"]->setText(tr("Verification of the posts"));
    _cardTitles["availability"]->setText(tr("Availability of the old posts"));
    _checkOldCB->setText(tr("Check again from time to time that the old posts are still on the servers"));
    _checkOldDaysLbl->setText(tr("Check each post again after (days):"));
    _checkOldSampleLbl->setText(tr("Articles asked for each post (0: all):"));
    _checkOldSampleSB->setToolTip(tr("A sample spread over the whole post is enough to see that it starts to disappear, and is much lighter for the server."));
    _checkOldHint->setText(tr("Once an hour, when nothing is being posted, up to %1 posts of the History are checked with the servers marked \"use to verify\" "
                              "(else the enabled servers). The result goes in the History; a post that starts to disappear is notified "
                              "(Notifications, \"post has errors\"). It stops when a post starts.").arg(AvailabilityMonitor::MAX_POSTS_PER_PASS));
    if (!_ngPost->availability()->isRunning())
        _checkOldNowButton->setText(tr("Check now"));
    _genSfvCB->setText(tr("Add an SFV check file to the post"));
    _genSfvCB->setToolTip(tr("An SFV file lists the CRC32 of each file. Whoever downloads the post can use it to check that the files are the same as the ones posted. "
                             "It is posted with the files and a copy is written next to the NZB. When the file names are hidden it is not posted, only the copy is written."));
    _verifyCB->setText(tr("Verify each post: check that its Articles are on the server"));
    _verifyCB->setToolTip(tr("Once the upload is finished, the server is asked for every Article (it is quick: nothing is downloaded)."));
    _verifyWaitLbl->setText(tr("Wait before checking (seconds):"));
    _verifyWaitSB->setToolTip(tr("A new post can take some time to reach a server, especially the server of another provider. "
                                 "This wait is also made before each new try."));
    _verifyTriesLbl->setText(tr("Tries before an Article is declared missing:"));
    _verifyRepostCB->setText(tr("Post again by itself what is missing (and fix the NZB)"));
    _verifyHint->setText(tr("The servers marked \"use to verify\" in Servers are asked: a server of another provider shows that the post "
                            "has really spread (it can be disabled, to be used only to verify). If none is marked, the servers of the post "
                            "are asked. The files are deleted or moved only after the verification."));
    _cardTitles["interface"]->setText(tr("Interface"));
    _cardTitles["history"]->setText(tr("History of the uploads"));
    _cardTitles["notify"]->setText(tr("Notifications"));
    _notifyWhatLbl->setText(tr("What to notify"));
    _notifyWhereLbl->setText(tr("Where to send the messages"));
    _notifyOkCB->setText(tr("Notify when a post is finished"));
    _notifyErrCB->setText(tr("Notify when a post has errors or fails"));
    _notifyTrayCB->setText(tr("System notification (icon in the notification area)"));
    _notifyWhenLbl->setText(tr("Send:"));
    _notifyWhenCB->setItemText(0, tr("one message when all the posts are done"));
    _notifyWhenCB->setItemText(1, tr("a message after each post"));
    _notifyDiscordLbl->setText(tr("Discord webhook:"));
    _notifyTgTokenLbl->setText(tr("Telegram bot token:"));
    _notifyTgChatLbl->setText(tr("Telegram chat id:"));
    _notifyWebhookLbl->setText(tr("Other webhook:"));
    _notifyTestButton->setText(tr("Send a test message"));
    _cardTitles["notify_more"]->setText(tr("More channels"));
    const QString moreLbl[7] = {tr("Slack webhook:"), tr("ntfy address:"), tr("ntfy token (if needed):"), tr("Gotify server:"), tr("Gotify token:"),
                                tr("Pushover app token:"), tr("Pushover user key:")};
    for (int i = 0; i < 7; ++i)
        _notifyMoreLbls[i]->setText(moreLbl[i]);
    _notifyMoreEdits[1]->setPlaceholderText("https://ntfy.sh/mytopic");
    _notifyMoreEdits[3]->setPlaceholderText("https://gotify.example.com");
    _cardTitles["notify_email"]->setText(tr("Email"));
    const QString emailLbl[7] = {tr("Mail server (SMTP):"), tr("Port:"), tr("Security:"), tr("User:"), tr("Password:"), tr("From (address):"), tr("To (address):")};
    for (int i = 0; i < 7; ++i)
        _emailLbls[i]->setText(emailLbl[i]);
    _emailSecurityCB->setItemText(0, tr("STARTTLS (port 587)"));
    _emailSecurityCB->setItemText(1, tr("SSL/TLS (port 465)"));
    _emailSecurityCB->setItemText(2, tr("None (not safe)"));
    _emailToEdit->setPlaceholderText(tr("one or more addresses, separated by a comma"));
    _emailFromEdit->setPlaceholderText(tr("empty: the user, if it is an address"));
    _emailHint->setText(tr("The message has the same text as the other channels (never the password or the names of the files). "
                           "The password of the mail server is saved in clear text in the configuration file: with Gmail and similar use an application password."));
    _notifyHint->setText(tr("The messages never contain the password or the names of the files. The addresses and the token are saved "
                            "in clear text in the configuration file (like the other passwords): keep it private."));
    _cardTitles["queue"]->setText(tr("Queue of the posts"));
    _queueCB->setText(tr("Save the posts that are not finished, to post them again after a restart"));
    _queueHint->setText(tr("The queue also records the password of each archive in clear text (like the history). "
                           "Turning it off deletes the saved queue."));
    _cardTitles["transfer"]->setText(tr("Export and import the settings"));
    _exportSettingsButton->setText(tr("Export the settings..."));
    _importSettingsButton->setText(tr("Import the settings..."));
    _transferHint->setText(tr("To change computer or to share a configuration: the file has the settings, the profiles, the notifications chosen "
                              "and, if you want, the servers. It never has a password, a token, an address of a notification or a folder of this computer: "
                              "the servers imported are switched off until you type their password."));
    _cardTitles["support"]->setText(tr("Support the project"));
    _supportHint->setText(tr("%1 is free. If it is useful to you, you can support its development with a donation on Ko-fi.").arg(_ngPost ? _ngPost->appName() : "ngPost Deluxe"));
    _supportButton->setText(tr("Support on Ko-fi"));
    _supportButton->setToolTip(NgPost::supportUrl());
    _navButtons[NAV_HISTORY]->setText(tr("History"));
    _navButtons[NAV_HELP]->setText(tr("Help"));
    if (_help && _ngPost)
        _help->setLanguage(_ngPost->_lang);
    _historyCB->setText(tr("Save the history of the uploads"));
    _limitSpeedCB->setText(tr("Limit the upload speed to"));
    _maxSpeedSB->setSuffix(" " + tr("MB/s"));
    _limitSpeedHint->setText(tr("For all the connections and all the posts together, so the rest of your connection stays usable. "
                                "It can be changed while posting. Compression and par2 are not limited."));
    _duplicatesCB->setText(tr("Warn when a post is already in the history (same name and size)"));
    _duplicatesCB->setToolTip(tr("Quick Post asks before posting it again; the auto posting skips it."));
    _searchHistoryCB->setText(tr("Suggest the last searches in the page Search"));
    _searchHistoryCB->setToolTip(tr("The last 50 texts searched are kept on this computer (not in the exported settings) and suggested while you type."));
    _searchHistoryClearButton->setText(tr("Clear the searches"));
    _historyPathButton->setToolTip(tr("Choose the history file"));
    _historyHint->setText(tr("The history also records the password of each archive in clear text: "
                             "it stays on this computer, but anyone using it can read the file."));
    if (_history)
        _history->retranslate();

    _ui->langLbl->setText(tr("Language"));
    _ui->nzbPathLbl->setText(tr("Folder"));
    _themeLbl->setText(tr("Theme"));
    _themeCB->setItemText(0, tr("Follow Windows"));
    _themeCB->setItemText(1, tr("Light"));
    _themeCB->setItemText(2, tr("Dark"));
    _autoSaveHint->setText(tr("The settings are saved automatically after each change."));
    _ui->saveButton->setText(tr("Save now"));
    _ui->logBox->setTitle(QString());
    if (_logToggle)
        _logToggle->setText((_logOpen ? QString::fromUtf8("\u25be ") : QString::fromUtf8("\u25b8 ")) + tr("Log"));
    setJobLabel(_jobName);
}

void MainWindow::_retranslateGroups()
{
    if (!_groupsEdit || !_groupPolicyCB)
        return;
    _groupsEdit->retranslate();
    _groupPolicyCB->setItemText(0, tr("All the groups in every post"));
    _groupPolicyCB->setItemText(1, tr("One random group for each post"));
    _groupPolicyCB->setItemText(2, tr("One random group for each file (with Obfuscate Articles)"));
    _groupPolicyCB->setToolTip(tr("When there are several groups: where the posts go. \"For each file\" needs the obfuscation of the Articles."));
}

QStringList MainWindow::invalidGroups() const { return _groupsEdit->invalidGroups(); }
bool MainWindow::hasGroups() const { return !_groupsEdit->groups().isEmpty(); }
void MainWindow::showServersPage()  { _navButtons[NAV_SERVERS]->click(); }
void MainWindow::showGuidedPage()   { _navButtons[NAV_GUIDED]->click(); }
QStringList MainWindow::groupsList() const { return _groupsEdit ? _groupsEdit->groups() : QStringList(); }
void MainWindow::showSettingsPage(int category)
{
    _navButtons[NAV_SETTINGS]->click();
    if (category >= 0 && category < NB_CATS && _settingsStack)
    {
        _settingsCats[category]->setChecked(true);
        _settingsStack->setCurrentIndex(category);
    }
}

void MainWindow::_startUpdateCheck()
{
    if (!_ngPost->_checkUpdates || _ngPost->_updateLastCheck == QDate::currentDate().toString(Qt::ISODate))
        return;
    _ngPost->_updateChecker.check(NgPost::sVersion);
}

void MainWindow::updateFirstSteps()
{
    if (!_firstSteps || !_servers || !_groupsEdit)
        return;
    int nbEnabled = 0;
    for (const NntpServerParams &srv : _servers->servers())
        if (srv.enabled)
            ++nbEnabled;
    if (nbEnabled == 0)
    {
        _firstStepsAction = 0;
        _firstStepsText->setText(tr("<b>Before your first post:</b> add a server, the place where your files are uploaded (the data of your Usenet provider)."));
        _firstStepsButton->setText(tr("Open Servers"));
    }
    else if (!hasGroups())
    {
        _firstStepsAction = 1;
        _firstStepsText->setText(tr("<b>Before your first post:</b> add at least one newsgroup, the place where your files are posted."));
        _firstStepsButton->setText(tr("Open Settings"));
    }
    else
        _firstStepsAction = -1;
    _firstSteps->setVisible(_firstStepsAction >= 0);
    if (_home)
        _home->setGuide(nbEnabled > 0, hasGroups());
    _updateWhatsNew();
}

void MainWindow::_updateWhatsNew()
{
    if (!_home || !_ngPost)
        return;
    const QString current = VersionNumber::clean(NgPost::sVersion);
    QString &seen = _ngPost->_lastSeenVersion;
    if (current.isEmpty() || seen == current)
    {
        _home->setWhatsNew(QString());
        return;
    }
    if (seen.isEmpty() && _ngPost->_nntpServers.isEmpty())
    {
        // a first installation (no server yet): there is nothing "new" for this user, the first steps are enough
        seen = current;
        scheduleAutoSave();
        _home->setWhatsNew(QString());
        return;
    }
    _home->setWhatsNew(seen.isEmpty() || VersionNumber::isNewer(current, seen) ? current : QString());
}

void MainWindow::showWhatsNew()
{
    _navButtons[NAV_HELP]->click();
    if (_help)
        _help->showPage("14-whats-new.md");
    _ngPost->_lastSeenVersion = NgPost::sVersion;
    _updateWhatsNew();
    scheduleAutoSave();
}

bool MainWindow::checkGroups()
{
    QStringList bad = _groupsEdit->invalidGroups();
    if (_groupsEdit->groups().isEmpty())
    {
        logError(tr("There is no newsgroup: add at least one in the Settings (Newsgroups)."));
        return false;
    }
    if (!bad.isEmpty())
    {
        logError(tr("These newsgroups are not valid: %1. Fix them in the Settings (Newsgroups).").arg(bad.join(", ")));
        return false;
    }
    return true;
}

void MainWindow::_updateThemeButton()
{
    if (!_themeButton || !_ngPost)
        return;
    QString mode = _ngPost->theme() == "light" ? tr("Light") : _ngPost->theme() == "dark" ? tr("Dark") : tr("Auto");
    _themeButton->setText(tr("Theme: %1").arg(mode));
}

void MainWindow::onThemeApplied()
{
    if (!_pages || !_ngPost)
        return;
    if (_history)
        _history->refreshColors();
    if (_home)
        _home->refreshColors();
    if (_search)
        _search->refreshColors();
    bool dark = _ngPost->isDarkTheme();
    QColor normal  = dark ? QColor("#d6d6d6") : QColor("#3b3b3b");
    QColor checked = dark ? QColor("#4cc2ff") : QColor("#0067c0");
    static const char *icons[NB_NAV] = {":/icons/nav_home.png", ":/icons/nav_guided.png", ":/icons/nav_quick.png", ":/icons/nav_auto.png", ":/icons/nav_posts.png", ":/icons/nav_indexer.png", ":/icons/nav_nzb.png",
                                        ":/icons/nav_servers.png", ":/icons/nav_settings.png",
                                        ":/icons/nav_history.png", ":/icons/nav_help.png"};
    for (int i = 0; i < NB_NAV; ++i)
        _navButtons[i]->setIcon(_navIcon(icons[i], normal, checked));
    _themeButton->setIcon(_navIcon(":/icons/nav_theme.png", normal, checked));
    _searchButton->setIcon(_navIcon(":/icons/nav_search.png", normal, checked));
    _adaptIcons();
    _adaptTabIcons();
    _aboutButton->setIcon(_navIcon(":/icons/nav_about.png", normal, checked));
    setPauseIcon(_pauseIcon);
    _updateThemeButton();
}

void MainWindow::onNavClicked(int id)
{
    const int pageBefore = _pages->currentIndex();
    switch (id)
    {
    case NAV_HOME:
        _pages->setCurrentIndex(PAGE_HOME);
        break;
    case NAV_GUIDED:
        _pages->setCurrentIndex(PAGE_GUIDED);
        break;
    case NAV_QUICK:
        _pages->setCurrentIndex(PAGE_POSTS);
        if (_ui->postTabWidget->currentIndex() == 1)
            _ui->postTabWidget->setCurrentIndex(0);
        break;
    case NAV_AUTO:
        _pages->setCurrentIndex(PAGE_POSTS);
        _ui->postTabWidget->setCurrentIndex(1);
        break;
    case NAV_LIST:
        _pages->setCurrentIndex(PAGE_LIST);
        break;
    case NAV_SEARCH:
        _pages->setCurrentIndex(PAGE_SEARCH);
        if (_search)
            _search->focusSearch();
        break;
    case NAV_NZB:
        _pages->setCurrentIndex(PAGE_NZB);
        break;
    case NAV_SERVERS:
        _pages->setCurrentIndex(PAGE_SERVERS);
        break;
    case NAV_SETTINGS:
        _pages->setCurrentIndex(PAGE_SETTINGS);
        break;
    case NAV_HISTORY:
        _pages->setCurrentIndex(PAGE_HISTORY);
        break;
    case NAV_HELP:
        _pages->setCurrentIndex(PAGE_HELP);
        break;
    }
    _postsTitle->setText(_navButtons[id == NAV_AUTO ? NAV_AUTO : NAV_QUICK]->text());
    if (_pages->currentIndex() != pageBefore)
        _fadeIn(_pages->currentWidget());
}

void MainWindow::onPostTabChanged(int index)
{
    if (_pages->currentIndex() != PAGE_POSTS)
        return;
    int nav = index == 1 ? NAV_AUTO : NAV_QUICK;
    _navButtons[nav]->setChecked(true);
    _postsTitle->setText(_navButtons[nav]->text());
}

void MainWindow::onThemeSelected(int index)
{
    static const char *themes[3] = {"auto", "light", "dark"};
    if (index < 0 || index > 2 || !_ngPost)
        return;
    _ngPost->setTheme(themes[index]);
    // the status colours of the existing tabs keep their old colour until their next update
}

void MainWindow::onThemeButtonClicked()
{
    // Auto -> Light -> Dark -> Auto
    _themeCB->setCurrentIndex((_themeCB->currentIndex() + 1) % 3);
}

// the black icons of the original ngPost (trash, pause, file...) are lightened on the dark theme
void MainWindow::_adaptIcons()
{
    if (!_ngPost)
        return;
    bool dark = _ngPost->isDarkTheme();
    for (QAbstractButton *b : findChildren<QAbstractButton*>())
    {
        if (b->objectName() == "navButton")
            continue;
        QVariant orig = b->property("ngOrigIcon");
        if (!orig.isValid())
        {
            if (b->icon().isNull())
                continue;
            // keep only the icons that are black/grey (no colour)
            QImage img = b->icon().pixmap(32, 32).toImage().convertToFormat(QImage::Format_ARGB32);
            bool mono = true, hasPixel = false;
            for (int y = 0; y < img.height() && mono; ++y)
                for (int x = 0; x < img.width(); ++x)
                {
                    QColor c = QColor::fromRgba(img.pixel(x, y));
                    if (c.alpha() < 40)
                        continue;
                    hasPixel = true;
                    if (c.hsvSaturation() > 40 || c.lightness() > 110)
                    {
                        mono = false;
                        break;
                    }
                }
            if (!mono || !hasPixel)
            {
                b->setProperty("ngOrigIcon", QIcon());
                continue;
            }
            b->setProperty("ngOrigIcon", b->icon());
            orig = b->property("ngOrigIcon");
        }
        QIcon icon = orig.value<QIcon>();
        if (icon.isNull())
            continue; // not a black icon
        if (!dark)
            b->setIcon(icon);
        else
        {
            QPixmap pix = icon.pixmap(64, 64);
            QPainter p(&pix);
            p.setCompositionMode(QPainter::CompositionMode_SourceIn);
            p.fillRect(pix.rect(), QColor("#d6d6d6"));
            p.end();
            b->setIcon(QIcon(pix));
        }
    }
}

void MainWindow::_fixIconButtons()
{
    // the small "..." buttons (choose a file or a folder) become folder icons
    for (QPushButton *b : findChildren<QPushButton*>())
    {
        if (b->text().trimmed() == "...")
        {
            b->setText(QString());
            b->setIcon(QIcon(":/icons/folder.png"));
            if (b->objectName() != "iconButton")
            {
                b->setObjectName("iconButton");
                b->style()->unpolish(b);
                b->style()->polish(b);
            }
        }
    }
    _adaptIcons();
}

void MainWindow::_updateHistorySettings()
{
    QString path = _ngPost->historyFile();
    if (path.isEmpty() && !_ngPost->_postHistoryFile.isEmpty())
        path = _ngPost->_postHistoryFile;
    _historyPathEdit->setText(QDir::toNativeSeparators(path));
    _historyPathEdit->setEnabled(_ngPost->_historyEnabled);
    _historyPathButton->setEnabled(_ngPost->_historyEnabled);
}

void MainWindow::onQueueToggled(bool checked)
{
    _ngPost->queueSetEnabled(checked);
    scheduleAutoSave();
}

void MainWindow::_offerQueue()
{
    PostQueue *queue = _ngPost->postQueue();
    if (!queue || queue->size() == 0)
        return;

    // what is waiting
    QStringList lines;
    int nbWaiting = 0, nbMissing = 0;
    for (const QJsonObject &entry : queue->entries())
    {
        if (entry.value("state").toString() == PostQueue::sStateMissing)
        {
            RepostInfo info = PostQueue::repostFromJson(entry.value("missing").toObject());
            lines << tr("%1: %2 Article(s) to post again").arg(QFileInfo(info.nzbPath).fileName()).arg(info.nbArticles());
            ++nbMissing;
        }
        else
        {
            int nbPosted = 0; // Articles saved as posted: the post continues from there
            for (const QJsonValue &f : entry.value("progress").toObject().value("files").toArray())
                nbPosted += f.toObject().value("posted").toObject().size();
            if (nbPosted > 0)
                lines << tr("%1: continues where it stopped (%2 Articles already posted)").arg(
                             QFileInfo(entry.value("nzb").toString()).fileName()).arg(nbPosted);
            else
                lines << tr("%1: to post again from the beginning").arg(QFileInfo(entry.value("nzb").toString()).fileName());
            ++nbWaiting;
        }
    }

    QMessageBox box(QMessageBox::Question, tr("Posts that were not finished"),
                    tr("%1 post(s) were not finished the last time ngPost was closed.\n\n"
                       "Resume: they are started again (a post that was being sent continues where it stopped, if the files prepared for it are still there).\n"
                       "Discard: they are removed from the queue.\n"
                       "Decide later: they stay in the queue and will be offered again at the next start.").arg(queue->size()),
                    QMessageBox::NoButton, this);
    box.setDetailedText(lines.join("\n"));
    QPushButton *resume  = box.addButton(tr("Resume"), QMessageBox::AcceptRole);
    QPushButton *discard = box.addButton(tr("Discard"), QMessageBox::DestructiveRole);
    box.addButton(tr("Decide later"), QMessageBox::RejectRole);
    box.setDefaultButton(resume);
    box.exec();

    if (box.clickedButton() == discard)
    {
        queue->clear();
        return;
    }
    if (box.clickedButton() != resume)
        return;

    const QList<QJsonObject> entries = queue->entries(); // copy: the entries change while we go
    int lastId = -1;
    for (const QJsonObject &entry : entries)
    {
        const QString id = entry.value("id").toString();
        QString error;
        PostingJob *job = nullptr;
        if (entry.value("state").toString() == PostQueue::sStateMissing)
        {
            RepostInfo info = PostQueue::repostFromJson(entry.value("missing").toObject());
            info.queueId = id;
            QString problem = NgPost::queueProblemMissing(info);
            if (!problem.isEmpty())
            {
                logError(tr("Queue: can't post again the missing Articles of %1: %2").arg(
                             QFileInfo(info.nzbPath).fileName(), problem));
                queue->remove(id);
                continue;
            }
            _ngPost->_log(tr("Queue: posting again the %1 missing Articles of %2").arg(info.nbArticles()).arg(
                              QFileInfo(info.nzbPath).fileName()));
            job = PostingJob::createRepostJob(_ngPost, info, nullptr);
        }
        else
        {
            job = PostingJob::fromQueueEntry(_ngPost, entry, nullptr, error);
            if (!job)
            {
                logError(tr("Queue: can't post again %1: %2").arg(
                             QFileInfo(entry.value("nzb").toString()).fileName(), error));
                queue->remove(id);
                continue;
            }
            if (job->continuesPost())
                _ngPost->_log(tr("Queue: continuing %1 where it stopped (%2 Articles already posted)").arg(job->nzbName()).arg(job->nbAlreadyPosted()));
        }
        if (!job)
            continue;
        job->setOrigin("quick");
        _ngPost->startPostingJob(job, true); // same order, priority and pause as before
        if (lastId < 0)
            lastId = job->postId();
    }
    if (lastId >= 0)
        showPostsPage(lastId);
}

void MainWindow::_copyLogForReport()
{
    Diagnostics &diag = Diagnostics::instance();
    for (const NntpServerParams *srv : _ngPost->_nntpServers)
    {
        diag.addSecret(QString::fromStdString(srv->pass), "<server password>");
        diag.addSecret(QString::fromStdString(srv->user), "<server user>");
    }
    diag.addSecret(_ngPost->_rarPassFixed, "<fixed archive password>");
    for (const Newznab::Indexer &idx : _ngPost->_indexers)
        diag.addSecret(idx.apiKey, "<api key>");
    for (const Downloader::Program &prog : _ngPost->_downloaders)
    {
        diag.addSecret(prog.apiKey, "<api key>");
        diag.addSecret(prog.password, "<password>");
    }
    if (_ngPost->_urlNzbUpload)
        diag.addSecret(_ngPost->_urlNzbUpload->password(), "<password>");
    QStringList lines;
    const int from = qMax(0, _logLines.size() - 300);
    for (int i = from; i < _logLines.size(); ++i)
        if (_logMatches(_logLines.at(i)))
            lines << _logLines.at(i).text;
    QString text = QString("%1 v%2 - %3 (%4)\nlast %5 lines of the log:\n\n")
                       .arg(QString::fromUtf8(NgPost::sAppName), NgPost::versionLabel(), QSysInfo::prettyProductName(),
                            QSysInfo::currentCpuArchitecture()).arg(lines.size())
                   + lines.join("\n");
    QGuiApplication::clipboard()->setText(diag.mask(text));
    _ui->logBrowser->append(QString("<span style='color:gray'>%1</span>").arg(tr("The log has been copied (passwords, usernames and file names are masked).").toHtmlEscaped()));
}

void MainWindow::_fadeIn(QWidget *page)
{
    if (!page || _ngPost->_reduceAnimations || !isVisible())
        return;
    QGraphicsOpacityEffect *fx = new QGraphicsOpacityEffect(page);
    fx->setOpacity(0.);
    page->setGraphicsEffect(fx);
    QPropertyAnimation *a = new QPropertyAnimation(fx, "opacity", fx);
    a->setDuration(160);
    a->setStartValue(0.);
    a->setEndValue(1.);
    connect(a, &QPropertyAnimation::finished, page, [page](){ page->setGraphicsEffect(nullptr); }); // (the effect is deleted with it)
    a->start();
}

void MainWindow::_openQuickSearch()
{
    if (!_quickSearch)
        _quickSearch = new QuickSearchDialog(this, !_ngPost->_reduceAnimations);
    QList<QuickSearchDialog::Item> items;
    auto add = [&items](const QString &title, const QString &sub, const QString &group, std::function<void()> run){
        items.append({title, sub, group, run});
    };
    // pages
    for (int i = 0; i < NB_NAV; ++i)
        add(_navButtons[i]->text(), QString(), "Page", [this, i](){ _navButtons[i]->click(); });
    // actions
    add(tr("New post"), tr("Quick Post"), "Action", [this](){ _navButtons[NAV_QUICK]->click(); });
    add(tr("Check an NZB..."), tr("History"), "Action", [this](){ _navButtons[NAV_HISTORY]->click(); _history->openCheckNzb(); });
    if (_ngPost->hasPostingJobs())
        add(_ngPost->isPaused() ? tr("Resume the posts") : tr("Pause all"), QString(), "Action", [this](){
            if (_ngPost->isPaused()) _ngPost->resume(); else _ngPost->pause();
        });
    add(tr("Change the theme"), _themeButton->text(), "Action", [this](){ _themeButton->click(); });
    add(_ngPost->_reduceAnimations ? tr("Turn the animations on") : tr("Reduce animations"), QString(), "Action", [this](){
        _reduceAnimCB->setChecked(!_ngPost->_reduceAnimations);
    });
    add(tr("Save a diagnostic report"), QString(), "Action", [this](){ onDiagnosticReport(); });
    add(tr("Copy the log for a report"), QString(), "Action", [this](){ _copyLogForReport(); });
    add(tr("Import settings"), QString(), "Action", [this](){ onImportSettings(); });
    // the posts of the session
    if (const PostList *list = _ngPost->postList())
        for (int i = list->entries().size() - 1; i >= 0; --i)
        {
            const PostEntry &e = list->entries().at(i);
            const int id = e.id;
            add(e.name, PostsWidget::stateText(e.state), "Post", [this, id](){ showPostsPage(id); });
        }
    // the history
    {
        const QList<HistoryWidget::Entry> entries = HistoryWidget::readEntries(_ngPost);
        for (int i = entries.size() - 1; i >= 0; --i)
            add(entries.at(i).name, QLocale().toString(entries.at(i).date, QLocale::ShortFormat), "History", [this](){ _navButtons[NAV_HISTORY]->click(); });
    }
    _quickSearch->setHistorySearch([this](const QString &text){
        _navButtons[NAV_HISTORY]->click();
        _history->showSearch(text);
    });
    _quickSearch->setItems(items);
    _quickSearch->popup();
}

void MainWindow::_ensureTray()
{
    if (_tray || !QSystemTrayIcon::isSystemTrayAvailable())
        return;
    _tray = new QSystemTrayIcon(QIcon(":/icons/ngPost.png"), this);
    _trayMenu = new QMenu(this);
    QAction *open = _trayMenu->addAction(tr("Open %1").arg(QString::fromUtf8(NgPost::sAppName)));
    connect(open, &QAction::triggered, this, [this](){ _showFromTray(); });
    _trayMenu->addSeparator();
    _trayPauseAction = _trayMenu->addAction(tr("Pause all"));
    connect(_trayPauseAction, &QAction::triggered, this, [this](){
        if (_ngPost->isPaused())
            _ngPost->resume();
        else
            _ngPost->pause();
        _updateTray();
    });
    _trayMenu->addSeparator();
    QAction *quit = _trayMenu->addAction(tr("Quit"));
    connect(quit, &QAction::triggered, this, [this](){
        _quitting = true;
        _showFromTray();   // the question "close while still posting?" must be seen
        close();
        _quitting = false;
    });
    connect(_trayMenu, &QMenu::aboutToShow, this, &MainWindow::_updateTray);
    _tray->setContextMenu(_trayMenu);
    connect(_tray, &QSystemTrayIcon::messageClicked, this, [this](){ _showFromTray(_trayPostId); });
    connect(_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason){
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick)
        {
            if (isVisible() && !isMinimized() && isActiveWindow() && reason == QSystemTrayIcon::Trigger)
                hide();
            else
                _showFromTray();
        }
    });
    _trayTimer = new QTimer(this);
    connect(_trayTimer, &QTimer::timeout, this, &MainWindow::_updateTray);
    _trayTimer->start(2000);
    _tray->show();
    _updateTray();
}

void MainWindow::_updateTray()
{
    if (!_tray)
        return;
    int nbActive = 0;
    double speed = 0;
    if (const PostList *list = _ngPost->postList())
        for (const PostEntry &e : list->entries())
        {
            if (e.isFinished())
                continue;
            ++nbActive;
            if (e.state == PostEntry::State::UPLOADING)
                speed += e.speed;
        }
    QString tip = QString::fromUtf8(NgPost::sAppName);
    if (nbActive > 0)
        tip += "\n" + tr("%n active post(s)", "", nbActive);
    if (speed > 0)
        tip += QString::fromUtf8(" \xC2\xB7 ") + NfoWriter::humanSize(static_cast<qint64>(speed)) + "/s";
    if (nbActive == 0)
        tip += "\n" + tr("Nothing is running");
    _tray->setToolTip(tip);
    if (_trayPauseAction)
    {
        const bool paused = _ngPost->isPaused();
        _trayPauseAction->setText(paused ? tr("Resume") : tr("Pause all"));
        _trayPauseAction->setEnabled(_ngPost->hasPostingJobs());
    }
}

void MainWindow::showFromOutside(const QStringList &nzbs)
{
    setWindowState((windowState() & ~Qt::WindowMinimized) | Qt::WindowActive);
    show();
    showNormal();
    raise();
    activateWindow();
    if (!nzbs.isEmpty())
        openNzbInTools(nzbs);
}

void MainWindow::_showFromTray(int postId)
{
    showNormal();
    raise();
    activateWindow();
    if (postId >= 0 && _ngPost->postList() && _ngPost->postList()->entry(postId))
        showPostsPage(postId);
    else if (postId == -1 && _trayPostId == -2)
        _navButtons[NAV_LIST]->click();
    else if (postId == -3 && _search)
    {   // notice of a saved search
        _navButtons[NAV_SEARCH]->click();
        _search->openSaved(_traySearchId);
    }
}

void MainWindow::_applyTraySettings()
{
    // when the window can be hidden, the program must not quit when a dialog closes: the quit is done by closeEvent
    qApp->setQuitOnLastWindowClosed(!_ngPost->_trayOnClose);
    if (_ngPost->_trayIcon || _ngPost->_trayOnClose)
    {
        _ensureTray();
        if (_tray)
            _tray->show();
    }
    else if (_tray)
        _tray->hide();   // (shown again when a system notification comes)
}

void MainWindow::_showTrayMessage(const QString &title, const QString &text, int postId)
{
    if (!QSystemTrayIcon::isSystemTrayAvailable())
        return;
    ++_trayShown;
    _ensureTray();
    if (!_tray)
        return;
    if (!_tray->isVisible())
        _tray->show();
    _trayPostId = postId == -3 ? -3 : (postId < 0 ? -2 : postId);  // -2: no post, the page Posts is shown; -3: a saved search
    _tray->showMessage(title, text, QSystemTrayIcon::Information, 10000);
}

void MainWindow::onHistoryToggled(bool checked)
{
    _ngPost->_historyEnabled = checked;
    _updateHistorySettings();
    if (_history)
        _history->reload();
}

void MainWindow::onHistoryPathClicked()
{
    QString current = _ngPost->historyFile();
    QString path = QFileDialog::getSaveFileName(this, tr("History file"), current,
                                                tr("CSV files (*.csv)"), nullptr,
                                                QFileDialog::DontConfirmOverwrite); // an existing history is kept
    if (path.isEmpty())
        return;
    _ngPost->_postHistoryFile = path;
    _updateHistorySettings();
    if (_history)
        _history->reload();
    scheduleAutoSave();
}

void MainWindow::onHistoryUpdated()
{
    if (_history)
        _history->reload();
}
