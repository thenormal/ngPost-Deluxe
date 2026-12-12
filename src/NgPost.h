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

#ifndef NGPOST_H
#define NGPOST_H
#include "utils/CmdOrGuiApp.h"
#include "utils/Macros.h"

#include <QSet>
#include <QVector>
#include <QQueue>
#include <QFileInfo>
#include <QDate>
#include <QTextStream>
#include <QSettings>
#include <QTime>
#include <QMutex>
#include <QQueue>
#include <QCommandLineOption>
#include "ProgressInfo.h"
#include <QProcess>
#include <QNetworkAccessManager>
#include "utils/Notifier.h"
#include "utils/Newznab.h"
#include "utils/Downloader.h"
#include "utils/AfterPost.h"
#include "utils/UpdateChecker.h"
#include "utils/PostProfile.h"
#include "utils/PostRequest.h"
#include "RepostInfo.h"
#include "SpeedTest.h"
#include "utils/NfoWriter.h"
#include "utils/QueueOrder.h"
#include "utils/SettingsTransfer.h"
#include <QHash>
#include <functional>
#include <QNetworkProxy>
class QTranslator;
class NntpConnection;
struct NntpServerParams;
class NntpFile;
class NntpArticle;
class QCoreApplication;
class MainWindow;
class PostingJob;
class FoldersMonitorForNewFiles;
#ifdef __USE_TMP_RAM__
class QStorageInfo;
#endif
class NzbCheck;
class PostQueue;
class PostList;
struct RepostInfo;
class AvailabilityMonitor;

#define NB_ARTICLES_TO_PREPARE_PER_CONNECTION 3

#include <QTimer>

/*!
 * \brief The NgPost is responsible to manage the posting of all files, know when it is finished and write the nzb
 *
 * 1.: it parses the command line and /or the config file
 * 2.: it creates an NntpFile for each files to post
 * 3.: it creates the upload Threads (at least one)
 * 4.: it creates the NntpConnections and spreads them amongst the upload Threads
 * 5.: it prepares 2 Articles for each NntpConnections (yEnc encoding done)
 * 6.: it updates the progressbar bar when Articles are posted
 * 7.: it writes NntpFile to the nzb file when they are fully posted
 * 8.: it handles properly the shutdown
 *
 */
class NgPost : public QObject, public CmdOrGuiApp
{
    Q_OBJECT

    friend class MainWindow; //!< so it can access all parameters
    friend class PostingWidget;
    friend class AutoPostWidget;
    friend class ProfileBar;
    friend class PostTargetsBox;
    friend class NfoCard;
    friend class PostingJob;
    friend class AboutNgPost;
    friend class GuidedPostWidget;
    friend class StatsWidget;
    friend class HistoryWidget;
    friend class HomeWidget;
    friend class SearchWidget;
    friend class PostsWidget;
    friend class IndexersWidget;
    friend class DownloadersWidget;
    friend class AfterPostWidget;
    friend class AvailabilityMonitor;
    friend class NzbCheckDialog;

public:
    enum LOG_LEVEL {LOG_INFO = 0, LOG_PHASE, LOG_OK, LOG_WARN, LOG_DEBUG}; //!< colors of the log in the GUI

    enum class Opt {HELP = 0, LANG, VERSION, CONF, SHUTDOWN_CMD, CHECK, QUIET, PROXY_SOCKS5,
                    DISP_PROGRESS, DEBUG, DEBUG_FULL, POST_HISTORY, FIELD_SEPARATOR, NZB_RM_ACCENTS,
                    RESUME_WAIT, NO_RESUME_AUTO, SOCK_TIMEOUT, PREPARE_PACKING,
                    INPUT, OUTPUT, NZB_PATH, THREAD, NZB_UPLOAD_URL, NZB_POST_CMD,
                    MONITOR_FOLDERS, MONITOR_EXT, MONITOR_IGNORE_DIR, MONITOR_SEC_DELAY_SCAN,
                    MSG_ID, META, ARTICLE_SIZE, FROM, GROUPS, NB_RETRY, GEN_FROM,
                    OBFUSCATE, INPUT_DIR, AUTO_DIR, MONITOR_DIR, DEL_AUTO, MOVE_POSTED, EXPORT_SETTINGS, IMPORT_SETTINGS,
                    TMP_DIR, RAR_PATH, RAR_EXTRA, RAR_SIZE, RAR_MAX, KEEP_RAR,
            #ifdef __USE_TMP_RAM__
                    TMP_RAM, TMP_RAM_RATIO,
            #endif
                    PAR2_PCT, PAR2_PATH, PAR2_ARGS,
                    PACK, COMPRESS, GEN_PAR2, GEN_NAME, GEN_PASS, LENGTH_NAME, LENGTH_PASS,
                    RAR_NAME, RAR_PASS, RAR_NO_ROOT_FOLDER,
                    AUTO_CLOSE_TABS, AUTO_COMPRESS, GROUP_POLICY, LOG_IN_FILE,
                    SERVER, HOST, PORT, SSL, USER, PASS, CONNECTION, ENABLED, NZBCHECK
                   };

private:
    enum class GROUP_POLICY {ALL, EACH_POST, EACH_FILE};
    static const QMap<GROUP_POLICY, QString> sGroupPolicies;


    static const QMap<Opt, QString> sOptionNames;

    enum class PostCmdPlaceHolders {nzbPath, nzbName, rarName, rarPass, groups,
                                   nbArticles, nbArticlesFailed, sizeInByte, nbFiles};

    static const QMap<PostCmdPlaceHolders, QString> sPostCmdPlaceHolders;

    enum class AppMode {CMD = 0, HMI = 1}; //!< supposed to be CMD but a simple HMI has been added

    enum class ERROR_CODE : ushort {NONE=0, COMPLETED_WITH_ERRORS,
                                    ERR_CONF_FILE, ERR_WRONG_ARG, ERR_NO_INPUT,
                                    ERR_DEL_AUTO, ERR_AUTO_NO_COMPRESS, ERR_AUTO_INPUT,
                                    ERR_MONITOR_NO_COMPRESS, ERR_MONITOR_INPUT,
                                    ERR_NB_THREAD, ERR_ARTICLE_SIZE, ERR_NB_RETRY, ERR_PAR2_ARGS,
                                    ERR_SERVER_REGEX, ERR_SERVER_PORT, ERR_SERVER_CONS,
                                    ERR_INPUT_READ
                                   };

private:
    mutable QTextStream   _cout; //!< stream for stdout
    mutable QTextStream   _cerr; //!< stream for stderr

    ERROR_CODE            _err;
    ushort                _debug;
    bool                  _dispProgressBar;
    bool                  _dispFilesPosting;

    QString               _nzbName; //!< name of nzb that we'll write (without the extension)
    int                   _nbFiles;  //!< number of files to post in this iteration

    QList<NntpServerParams*> _nntpServers; //!< the servers parameters
    QList<NntpServerParams*> _removedServers; //!< servers removed from the GUI: kept until the end (connections may still use them)

    bool                 _obfuscateArticles;  //!< shall we obfuscate each Article (subject + from)
    bool                 _obfuscateFileName;  //!< for single file or folder, rename it with a random name prior to compress it

    bool                 _genFrom;
    bool                 _saveFrom;
    std::string          _from;               //!< email of poster (if empty, random one will be used for each file)

    QMap<QString, QString> _meta;    //!< list of meta to add in the nzb header (typically a password)
    QList<QString>         _grpList; //!< Newsgroup where we're posting in a list format to write in the nzb file
    int                    _nbGroups;

    int     _nbThreads;     //!< size of the ThreadPool
    int     _socketTimeOut; //!< socket timeout
    QString _nzbPath;       //!< default path where to write the nzb files
    QString _nzbPathConf;       //!< default path where to write the nzb files

    QTimer    _progressbarTimer;      //!< timer to refresh the upload information (progressbar bar, avg. speed)
    const int _refreshRate;        //!< refresh rate

#ifdef __USE_TMP_RAM__
    static constexpr double sRamRatioMin = 1.10;
    static constexpr double sRamRatioMax = 2.;
    QStorageInfo *_storage;
    QString       _ramPath;
    double        _ramRatio;
#endif
    QString     _tmpPath;
    QString     _rarPath;
    QString     _rarArgs;
    uint        _rarSize;
    uint        _rarMax;
    bool        _useRarMax;
    uint        _par2Pct;
    QString     _par2Path;
    QString     _par2Args;
    QString     _par2PathConfig;

    bool        _doCompress;
    bool        _doPar2;
    bool        _genName;
    bool        _genPass;

    uint        _lengthName;
    uint        _lengthPass;
    QString     _rarName;
    QString     _rarPass;
    QString     _rarPassFixed;

    QString     _inputDir;

    // Thread safe, only main thread is using this (NgPost or HMI)
    PostingJob         *_activeJob;
    QQueue<PostingJob*> _pendingJobs;
    PostingJob         *_packingJob;

    // the posts of the session as the user sees them (GUI page Posts, later the web panel and the API)
    PostList           *_postList;
    QTimer             *_postListTimer;   //!< refreshes the progress of the running posts
    QHash<int, RepostInfo> _missingOfPost; //!< (GUI) Articles of the finished posts that can be posted again

    QString     _historyFieldSeparator;
    QString     _postHistoryFile;      //!< POST_HISTORY of the config (explicit file)
    bool        _historyEnabled;       //!< history of the uploads (on by default, key "history" in the config)
    bool        _historyKeyInConfig;   //!< false the first time: the user is informed that the history is on
    bool        _settingsImported = false; //!< a file of settings was imported by the window: the config on disk is the new one, saveConfig() must not overwrite it before the restart
    QString     _configPath;           //!< config file in use (the default history file is created next to it)

    // persistent queue of the posts (ngPost_queue.json next to the config)
    PostQueue  *_postQueue    = nullptr;
    bool        _queueTried   = false; //!< we tried to open it (only once)
    bool        _queueEnabled = true;  //!< key "queue" of the config
    bool        _resumeQueue  = false; //!< command line: post again the unfinished posts (--resume_queue or key "resume_queue")
    Notifier    _notifier;             //!< notifications at the end of the posts (keys notify_*)
    UpdateChecker _updateChecker;      //!< looks for a newer release on GitHub (GUI only, once a day)
    bool        _checkUpdates = true;  //!< key check_updates
    QList<Newznab::Indexer> _indexers;      //!< sections [indexer]: the indexers of the page Search
    QList<Downloader::Program> _downloaders; //!< sections [downloader]: SABnzbd / NZBGet that receive the NZB files
    int         _postsFilter = 0;           //!< key posts_filter: chip chosen in the Posts page (0 all, 1 running, 2 waiting, 3 done, 4 problems)
    QString     _nzbDownloadPath;           //!< key nzb_download_path: where the NZB files found with the Search are saved
    bool        _openNzbAfterSave = false;  //!< key open_nzb_after_save: the NZB is opened with its program (SABnzbd, NZBGet...)
    bool        _reduceAnimations = false; //!< key reduce_animations: no fade between the pages, no animation
    bool        _trayIcon = true;      //!< key tray_icon: icon in the notification area (menu, speed, pause)
    bool        _trayOnClose = false;  //!< key tray_on_close: closing the window keeps the program running in the notification area
    bool        _homeStart = true;     //!< key home_start: the program starts on the page Home (else on the page Posts)
    QString     _updateLastCheck;      //!< key update_last_check (day of the last valid answer)
    QString     _lastSeenVersion;      //!< key last_seen_version: the version whose "What's new" the user has seen (or closed)
    PostRequest _guidedChoices;        //!< Guided Post: last choices (key guided_post, the files are not kept)
    bool        _guidedHasChoices = false;
    bool        _guidedSkipWhere  = false; //!< key guided_skip_where: skip the "Where to post" step when everything is set
    bool        _genNfo       = false; //!< write an NFO file next to the nzb (key "gen_nfo", --gen_nfo)
    bool        _genSfv       = false; //!< add an SFV check file to the post and write it next to the nzb (key "gen_sfv", --gen_sfv)
    bool        _nfoInPost    = false; //!< and post it with the files (key "nfo_in_post", --nfo_in_post)
    bool        _nfoPassword  = false; //!< write the password of the archive in it (key "nfo_password", --nfo_password)
    QList<PostProfile> _profiles;      //!< the profiles saved by the user (key "profile")
    QString     profilesText() const; //!< the lines "profile = ..." of the config file
    bool        _freshInstall = false; //!< there was no config file at the start: the GUI offers the profile "Recommended"
    double      _lastUploadSpeed = 0.; //!< bytes/s of the last upload of this session (0: none yet), for the estimated time
    PostProfile _quickOptions;         //!< Quick Post: options of the last session (key quick_options)
    bool        _quickOptionsSet = false;
    QString     _quickProfile;         //!< Quick Post: profile chosen when the program was closed (key quick_profile, empty = Custom)
    QString     _autoProfile;          //!< Auto Posting: same (key auto_profile)
    PostProfile _autoOptions;          //!< Auto Posting: options of the last session (key auto_options)
    bool        _autoOptionsSet = false;
    PostTargets _watchTargets;         //!< Auto Posting: newsgroups, servers, NZB folder and name of the posts of the watched folders
    QStringList _watchFolders;         //!< folders being watched by Auto Posting (keys watch_folder, one line each): offered again at the next start
    QStringList _favoriteGroups;       //!< newsgroups marked with a star (key favorite_groups): first in the suggestions
    uint        _nameCounter = 0;      //!< last number used by {n} in a name template (key name_counter)
    QString     _autoMode     = "choose"; //!< last mode of the Auto Posting page: choose, scan or watch (key "auto_mode")
    bool        _nfoMedia     = true;  //!< media information (MediaInfo) in the NFO (key "nfo_media", --no_nfo_media)
    QString     _mediaInfoPath;        //!< path of MediaInfo (key "mediainfo_path", --mediainfo_path), empty = automatic
    QString     _nfoText;              //!< free text added to the NFO (key "nfo_text", --nfo_text file)
    QString     _nfoStyle     = NfoWriter::styleKey(NfoWriter::DEFAULT_STYLE); //!< look of the NFO: classic, clean, box, scene, elegant, retro (key "nfo_style", --nfo_style)
    bool        _nfoBanner    = true;  //!< the big banner with the name of the program in the NFO (key "nfo_banner", --no_nfo_banner)
    bool        _nfoCredit    = true;  //!< the name of the program in the NFO: line at the end and "Posted with" (key "nfo_credit", --no_nfo_credit)
    bool        _nfoAscii     = false; //!< only ASCII characters in the NFO (key "nfo_ascii", --nfo_ascii)
    bool        _verifyPosts  = false; //!< check that the Articles are on the server once a post is uploaded (key "verify_posts", --verify)
    int         _verifyWait   = 30;    //!< seconds before the check, and between the tries (key "verify_wait")
    int         _verifyTries  = 3;     //!< times a missing Article is looked for before it is declared missing (key "verify_tries")
    bool        _verifyRepost = true;
    bool        _checkOld     = false; //!< check again the old posts from time to time (key "check_old_posts")
    int         _checkOldDays = 7;     //!< days between two checks of the same post (key "check_old_days")
    int         _checkOldSample = 200; //!< Articles asked for each post, 0: all (key "check_old_sample")
    bool        _checkOldOnce = false;
    bool        _speedTestOnce = false; //!< (command line --speed_test)
    int         _speedTestFailures = 0; //!< (command line --check_old) one pass, then exit
    AvailabilityMonitor *_availability = nullptr;  //!< post again by itself what is missing (key "verify_repost")
    bool        _searchHistory   = true; //!< the page Search suggests the last searches (key "search_history")
    bool        _checkDuplicates = true; //!< warn (GUI) / skip (auto, command line) a post already in the history (key "warn_duplicates", --allow_repost turns it off)
    bool        _limitSpeed = false;     //!< limit the upload speed of all the posts (key "limit_speed", --max_speed)
    double      _maxSpeed   = 10.;       //!< the limit in MB/s (1 MB = 1024 KB, like the speeds shown) (key "max_speed")
    bool        _limitSpeedKey = false;  //!< limit_speed was in the configuration (else max_speed alone turns the limit on)
    bool        _closingApp   = false; //!< the posts are stopped because the application closes: keep them in the queue
    QList<QDir> _autoDirs;

    FoldersMonitorForNewFiles *_folderMonitor;
    QThread                   *_monitorThread;
    bool                       _monitorPaused = false;
    QList<QFileInfo>           _pausedFiles;       //!< new files received while the watching is paused
    QDate                      _watchDay;
    int                        _watchOk = 0, _watchErrors = 0;
    bool                       _delAuto;
    QString                    _movePosted;   //!< folder "Posted": the posted files are moved there instead of deleted (key move_posted, --move_posted)

    bool          _monitor_nzb_folders;
    QStringList   _monitorExtensions;
    bool          _monitorIgnoreDir;
    ushort        _monitorSecDelayScan;

    bool          _keepRar;
    bool          _packAuto;
    QStringList   _packAutoKeywords;

    QString       _lang;
    QString       _theme;     //!< interface theme: auto (follows Windows), light or dark
    bool          _darkTheme; //!< theme currently applied
    QMap<QString, QTranslator*> _translators;

    QNetworkAccessManager _netMgr;
    QUrl *_urlNzbUpload;
    QString _urlNzbUploadStr;

    // after the post (1.7): what is done with the NZB once the post is complete
    AfterPost  *_afterPost = nullptr;
    bool        _nzbCopy   = false;  //!< copy in _nzbCopyFolder (key nzb_copy)
    QString     _nzbCopyFolder;      //!< key nzb_copy_folder
    bool        _nzbUpload = true;   //!< send to NZB_UPLOAD_URL (key nzb_upload; on when only the address is set)
    bool        _nzbSend   = false;  //!< send to a download program (key nzb_send)
    QString     _nzbSendTo;          //!< name of the program of the page Servers (key nzb_send_to)
    QString     _nzbSendCategory;    //!< empty: the category of the program (key nzb_send_category)

    //! values of the placeholders of NZB_POST_CMD
    struct PostCmdInfo {
        QString nzbPath, rarName, rarPass, groups;
        uint    nbArticles = 0, nbArticlesFailed = 0, nbFiles = 0;
        qint64  size = 0;
    };
    QHash<QString, PostCmdInfo> _postCmdWaiting; //!< nzb path => the post waits for its missing Articles posted again
    static PostCmdInfo postCmdInfo(PostingJob *job);

    bool       _doShutdownWhenDone;
    QProcess  *_shutdownProc;
    QString    _shutdownCmd;

    bool       _removeAccentsOnNzbFileName;
    bool       _autoCloseTabs;
    bool       _rarNoRootFolder;

    bool       _tryResumePostWhenConnectionLost;
    ushort     _waitDurationBeforeAutoResume;

    QStringList _nzbPostCmd;
    bool        _preparePacking;

    GROUP_POLICY _groupPolicy;

    NzbCheck    *_nzbCheck;
    bool         _quiet;


    QNetworkProxy _proxySocks5;
    QString       _proxyUrl;

    QFile        *_logFile;
    QTextStream  *_logStream;



    static constexpr const char *sDefaultShutdownCmdLinux   = "sudo -n /sbin/poweroff";
    static constexpr const char *sDefaultShutdownCmdWindows = "shutdown /s /f /t 0";
    static constexpr const char *sDefaultShutdownCmdMacOS   = "sudo -n shutdown -h now";


    static qint64 sArticleSize;
    static const QString sSpace;


    static const char *sAppName;
    static const QString sVersion;
    static const QString sStage;   //!< release stage (beta...)
    static const QString sSupportURL; //!< page to support the project (Ko-fi)

    static const QList<QCommandLineOption> sCmdOptions;
    static const QStringList sDefaultGroups;

    static const int sDefaultResumeWaitInSec     = 30;
    static const int sDefaultNumberOfConnections = 15;
    static const int sDefaultSocketTimeOut       = 30000;
    static const int sMinSocketTimeOut           = 5000;
    static const int sDefaultArticleSize         = 716800;
    static constexpr const char *sDefaultSpace   = "  ";
    static constexpr const char *sDefaultMsgIdSignature = "ngPost";
#if defined(WIN32) || defined(__MINGW64__)
    static constexpr const char *sDefaultNzbPath = ""; //!< local folder
    static constexpr const char *sDefaultConfig = "ngPost.conf";
#else
    static constexpr const char *sDefaultNzbPath = "/tmp";
    static constexpr const char *sDefaultConfig = ".ngPost";
#endif
    static constexpr const char *sDefaultLogFile = "ngPost.log";

    //! path of the default configuration file ($HOME/.ngPost, on Windows see the implementation)
    static QString defaultConfigPath();


    static const int sprogressbarBarWidth = 50;

public:
    ProgressInfo progressInfo() const; //!< state of the active post for the progress bar
    static QStringList progressParts(const ProgressInfo &info); //!< texts of the progress, the most important first
private:
    static const int sDefaultRefreshRate = 500; //!< how often shall we refresh the progressbar bar?

    static const QString sNgPostASCII;

    static const QString sMainThreadName;

    static const uint sDefaultLengthName = 17;
    static const uint sDefaultLengthPass = 13;
    static const uint sDefaultRarMax     = 99;
#if defined(__APPLE__)|| defined(__MACH__)
    static constexpr const char *sDefaultRarExtraOptions = "-ep1 -m0 -x.DS_Store";
#else
    static constexpr const char *sDefaultRarExtraOptions = "-ep1 -m0";
#endif
    static constexpr const char *sDefault7zOptions = "-mx0 -mhe=on";

    static const char *sFolderMonitoringName;
    static const char *sQuickJobName;

    static const int sNbPreparedArticlePerConnection = NB_ARTICLES_TO_PREPARE_PER_CONNECTION;


    static const char sDefaultFieldSeparator = ';';
    static constexpr const char *sTranslationPath = ":/lang";

    static constexpr const char *sNntpServerStrRegExp = "^(([^:]+):([^@]+)@@@)?([\\w\\.\\-_]+):(\\d+):(\\d+):(no)?ssl$";

    static constexpr const char *sProxyStrRegExp = "^(([^:]+):([^@]+)@)?([\\w\\.\\-_]+):(\\d+)$";

    static std::string sArticleIdSignature; //!< signature for Article message id (must be as a email address)
    static const std::string sRandomAlphabet;

#ifdef __COMPUTE_IMMEDIATE_SPEED__
    static const int sImmediateSpeedDurationMs = 3000;
#endif


public:
    explicit NgPost(int &argc, char *argv[]);
    ~NgPost() override;

    // pure virtual from CmdOrGuiApp
    bool parseCommandLine(int argc, char *argv[]) override;
    inline const char * appName() override;

    bool checkSupportSSL();
#ifdef __USE_HMI__
    int startHMI() override;
    void _listenForNewInstances(); //!< a second start of ngPost shows this window (and gives it its .nzb files)
    void applyTheme(); //!< light or dark theme (Fusion + :/theme/theme.qss), disabled with the env variable NGPOST_NO_THEME
    void setTheme(const QString &theme); //!< auto, light or dark (applied immediately)
    inline const QString &theme() const { return _theme; }
    inline bool isDarkTheme() const { return _darkTheme; }
    static bool systemUsesDarkTheme();
#endif
public:
    //! persistent queue of the posts (nullptr if off, without config file, or used by another ngPost)
    PostQueue *postQueue();

    inline PostList *postList() const { return _postList; }
    void postListJobGone(PostingJob *job); //!< (PostingJob destructor) a post that ends without onPostingJobFinished
    bool stopPost(int postId);             //!< stops a running post or cancels a waiting one (false: not running)
    int  nbMissingArticles(int postId) const; //!< Articles of a finished post that can be posted again (GUI)
    bool repostMissing(int postId);        //!< posts them again (a new post in the list)
    void forgetMissing(int postId);        //!< they won't be posted again (also removed from the queue)

    // queue of the posts that wait (page Posts): priority, order and pause of each post
    bool setPostPriority(int postId, int priority);           //!< a waiting post goes among the posts of its priority
    bool canMovePost(int postId, QueueOrder::Move move) const;
    bool movePost(int postId, QueueOrder::Move move);
    bool canDragPost(int postId) const;                       //!< a waiting post that is not already being prepared
    bool movePostBefore(int postId, int beforePostId);        //!< drag and drop (beforePostId -1: at the end)
    bool canPausePost(int postId) const;
    bool pausePost(int postId);   //!< a waiting post is skipped, the running one stops uploading (it pauses when its upload starts if it is compressed)
    bool resumePost(int postId);
    bool isPostPaused(int postId) const;
    bool isPostPrepared(int postId) const; //!< the next post, already compressed while the current one is uploading: it stays first
    QString queueFile() const;
    void queueSaveJob(PostingJob *job);  //!< (re)write the entry of the job (if it has one)
    void queueJobEnded(PostingJob *job); //!< remove the entry, keep it, or turn it into "missing Articles"
    void writeHistoryLine(PostingJob *job, const QString &verified); //!< (once per post) its line in the history file
    void queueJobUploaded(PostingJob *job); //!< the upload is done, the verification follows: a restart must not post it again
    void verificationStarted(PostingJob *job); //!< the bar of the window follows the verification (it stopped at the end of the upload)
    int  resumeQueue();                  //!< command line: post again the posts of the queue, returns the number of jobs
    //! why the missing Articles of the queue can't be posted again (empty if they can): nzb or files gone or modified
    static QString queueProblemMissing(const RepostInfo &info);
    void queueForget(const QString &id); //!< remove an entry (the user closed the tab of a post with missing Articles)
    void queueSetEnabled(bool enabled);  //!< off: the queue is deleted (it contains the archive passwords)
    QString historyFile() const;  //!< history file used (explicit POST_HISTORY or ngPost_history.csv next to the config), empty if off
    inline QString historyFieldSeparator() const { return _historyFieldSeparator; }
    static QStringList historyHeader();
    //! the original files of a post as one field of the history file: '|' between the paths, and '%', '|', the
    //! field separator and the line breaks written as %XX (a path can have any of them)
    static QString encodeHistoryPaths(const QFileInfoList &files, const QString &fieldSeparator);
    static QString encodeHistoryPaths(const QStringList &files, const QString &fieldSeparator);
    //! changes the column "verified" of a line of the history (the line of \a nzbPath written at \a date,
    //! or its last line if \a date is empty); \a value gets the old value. False if the line is not found
    bool setHistoryVerified(const QString &nzbPath, const QString &date, const std::function<QString(const QString &)> &value);
    //! result of a check and its date (columns "verified" and "last check")
    bool setHistoryCheck(const QString &nzbPath, const QString &date, const QString &verified, const QString &checkDate);
    bool updateHistoryLine(const QString &nzbPath, const QString &date, const std::function<void(QStringList &)> &edit);
    void historyChangedOutside(); //!< (GUI) the History page reads the file again
    //! columns of the history file
    static constexpr int HISTORY_COL_DATE = 0, HISTORY_COL_NAME = 1, HISTORY_COL_STATUS = 8, HISTORY_COL_NZB = 11,
                         HISTORY_COL_SOURCE = 17, HISTORY_COL_VERIFIED = 18, HISTORY_COL_LAST_CHECK = 19, HISTORY_COL_NZB_SENT = 20;
    AvailabilityMonitor *availability();    //!< the check of the old posts (created when needed)
    void updateAvailabilityMonitor();       //!< starts or stops the checks from time to time (option check_old_posts)
    static QStringList decodeHistoryPaths(const QString &field);

    QString historyProfile(const PostingJob *job) const; //!< options of the post as keys that are not translated: compress, password, par2:10, keep (or none)
    QString historyKind(const PostingJob *job) const;    //!< how it was posted: quick, choose, scan, watch (Auto Posting page) or cli
    //! date of the post already in the history with this nzb name and these input files (empty if none, or if the check is off)
    QString duplicateInPost(const QString &nzbName, const QFileInfoList &files) const;
    static qint64 inputSize(const QFileInfoList &files); //!< size of the files and folders (recursive)
#ifdef __USE_HMI__
#endif

    inline int errCode() const;


    QString parseDefaultConfig();

    //! starts the post, or puts it in the queue (by priority, or at the end with \p atEnd: posts resumed from the queue file)
    bool startPostingJob(PostingJob *job, bool atEnd = false);

    void updateGroups(const QString &groups);    


    inline int nbThreads() const;
    inline int getSocketTimeout() const;
    void applySpeedLimit(); //!< gives _limitSpeed / _maxSpeed to the SpeedLimiter (at once, even while posting)
    inline QString nzbPath() const;
    void setNzbName(const QFileInfo &fileInfo);
    QString nzbPath(const QString &monitorFolder);


    inline bool removeNntpServer(NntpServerParams *server);

    inline QString randomFrom(ushort length = 13) const;
    QString randomPass(uint length = 13) const;


    inline QList<QString> languages() const;

    inline bool isPosting() const;
    inline bool hasPostingJobs() const;
    void closeAllPostingJobs();

    bool hasMonitoringPostingJobs() const;

    // state of the folder watching (shown by the Auto Posting page)
    void pauseMonitoring();      //!< the new files wait, the posts already started go on
    void resumeMonitoring();     //!< the files that waited are posted
    void clearPausedMonitoring();//!< watching stopped: nothing waits anymore
    bool isMonitoringPaused() const { return _monitorPaused; }
    int  nbPausedFiles() const { return _pausedFiles.size(); }
    int  nbMonitoringJobs() const; //!< posts of the watching in progress or waiting
    void watchStatsToday(int &ok, int &withErrors); //!< posts of the watching finished today
    void closeAllMonitoringJobs();


    inline bool debugMode() const;
    inline bool debugFull() const;
    inline void setDebug(ushort level);

    inline bool dispPostingFile() const;

    void saveConfig(bool quiet = false);

    QString watchFoldersText() const; //!< the lines watch_folder = ... of the config file
    QString configFilePath() const; //!< the config file in use (--conf or the default one)
    //! writes the settings and profiles that can move to another computer (never a password nor a path), from the config file on disk
    bool exportSettings(const QString &path, const SettingsTransfer::ExportOptions &options, QString &err) const;
    //! reads an exported file and merges it in the config file on disk (\a apply false: only the summary). The old config is kept as ...before-import
    bool importSettings(const QString &path, const SettingsTransfer::ImportOptions &options, bool apply,
                        SettingsTransfer::Summary &summary, QString &err);

    void setDelFilesAfterPosted(bool delFiles);
    void setMovePosted(const QString &folder); //!< empty: no move (the jobs not finished follow)
    bool isPostedFolder(const QFileInfo &fi) const; //!< the "Posted" folder, ignored by the scans and the folder watching
    void addMonitoringFolder(const QString &dirPath);

    void changeLanguage(const QString &lang);


    void doNzbPostCMD(const PostCmdInfo &info);

    AfterPost::Settings afterPostSettings() const; //!< the destinations of the NZB (the program found by its name)
    //! the address NZB_UPLOAD_URL (empty: none); false and an error if the protocol is not http, https or ftp
    bool setNzbUploadUrl(const QString &url, QString *error = nullptr);
    //! the post is complete: the NZB goes to its destinations and NZB_POST_CMD runs (an incomplete post: nothing)
    void _afterPostDone(PostingJob *job, bool complete);
    //! sends the NZB of a post to the destinations again (History); the number of destinations (0: none is set, or the file is gone)
    int resendNzb(const QString &nzbPath, const QString &historyDate);
    //! the column "NZB sent" of the history: OK, FAILED, NOT SENT (post not complete), empty (nothing to send)
    void _setNzbSent(const QString &nzbPath, const QString &date, const QString &state);

    struct SendState { int pending = 0; bool failed = false; QString date; };
    QHash<QString, SendState> _sendStates; //!< nzb path => sendings of the history line not finished



    inline std::string from() const;

    inline bool removeRarRootFolder() const;

    bool isPaused() const;
    void pause(bool byUser = true); //!< byUser false: lost connection (the pause is not saved in the queue)
    void resume();

    inline bool tryResumePostWhenConnectionLost() const;
    inline ushort waitDurationBeforeAutoResume() const;

    inline QString groups() const;
    inline QStringList getPostingGroups() const;
    //! the groups of a post (empty: the ones of the Settings), with the policy of the Settings (one random group for each post...)
    QStringList getPostingGroups(const QStringList &groups) const;
    //! the key of a server in a profile or a post: user@host:port (host:port without login)
    static QString serverKey(const NntpServerParams &server);
    inline bool groupPolicyPerFile() const;

#ifdef __USE_TMP_RAM__
    inline bool useTmpRam() const;
    inline double ramRatio() const;
    qint64 ramAvailable() const;
    static qint64 recursiveSize(const QFileInfo &fi);
#endif

    inline bool nzbCheck() const;
    int nbMissingArticles() const;
    bool checkOldOnce() const { return _checkOldOnce; }
    bool speedTestOnce() const { return _speedTestOnce; }
    int  speedTestFailures() const { return _speedTestFailures; }
    void _runSpeedTests(); //!< (--speed_test) every enabled server, one after the other, then exit
    //! the result of a speed test in lines of text (command line, log)
    static QStringList speedTestReport(const QString &host, int currentCons, qint64 currentArticle, const SpeedTest::Result &res);
    int  nbOldPostsMissing() const; //!< (--check_old) posts with missing Articles

    inline QString par2ProgramName() const;
    inline bool useParPar() const;
    inline bool useMultiPar() const;

    inline void enableAutoPacking(bool enable = true);


signals:
    void log(QString msg, bool newline); //!< in case we signal from another thread
    void logLevel(QString msg, int level); //!< same with a level (LOG_LEVEL)
    void error(QString msg); //!< in case we signal from another thread
    void profilesChanged();   //!< a profile was saved or deleted
    void nfoOptionsChanged(); //!< the options of the NFO were changed (the cards of the GUI follow)

public slots:
#ifdef __USE_HMI__
    void onAboutClicked();
#endif


    void onPostingJobStarted();
    void onPackingDone();
    void onPostingJobFinished();

    void onShutdownProcReadyReadStandardOutput();
    void onShutdownProcReadyReadStandardError();
    void onShutdownProcFinished(int exitCode);
//    void onShutdownProcStarted();
//    void onShutdownProcStateChanged(QProcess::ProcessState newState);
    void onShutdownProcError(QProcess::ProcessError error);

    void _whenNotificationsSent(const std::function<void()> &action); //!< runs action now, or when the notifications being sent are done
    void _runShutdown();

#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
    void onNetworkAccessibleChanged(QNetworkAccessManager::NetworkAccessibility accessible);
#endif

private slots:
    void onLog(QString msg, bool newline);
    void onLogLevel(QString msg, int level);
    void onError(QString msg);
    void onErrorConnecting(QString err);
    void onRefreshprogressbarBar();

    void onNewFileToProcess(const QFileInfo &fileInfo);


private:
    void _loadTanslators();

    void _post(const QFileInfo &fileInfo, const QString &monitorFolder = "");
    void _finishPosting();

    PostingJob *_jobOfPost(int postId) const;
    void _postListAdd(PostingJob *job);     //!< a new post (waiting or started)
    void _postListRefresh(PostingJob *job); //!< state and progress of a post
    void _postListFinish(PostingJob *job);  //!< the post is over (done, with errors or stopped)
    void _onPostListTimer();
    void _dumpPostList() const;
    void _prepareNextPacking();
    QVector<QueueSlot> _queueSlots() const;
    bool _startNextJob();   //!< starts the first post of the queue that is not paused (false: none)
    void _queueChanged();   //!< after a change of the queue: list order, queue file, preparation of the next post
    void _refreshPost(PostingJob *job); //!< list and queue file of one post after a change of its priority or pause


    void _startMonitoring(const QString &folderPath);
    void _stopMonitoring();

    void _log(const QString &aMsg, bool newline = true) const; //!< log function for QString
    void _logLevel(const QString &aMsg, int level) const; //!< same, colored in the GUI (LOG_LEVEL)
    void _error(const QString &error) const;    
    void _error(const QString &error, ERROR_CODE code);


    void _syntax(char *appName);
    QString _parseConfig(const QString &configPath);

#ifdef __DEBUG__
    void _dumpParams() const;
#endif

    void _showVersionASCII() const;


// Static functions
public:
    inline static const QString &space();

    inline static qint64 articleSize();
    inline static const std::string &aticleSignature();

    inline static const QString & supportUrl();
    inline static QString versionLabel();
    inline static const QString & asciiArt();
    inline static QString asciiArtWithVersion();
    inline static QString desc(bool useHTML = false);

    inline static QString quickJobName();
    inline static QString folderMonitoringName();

    inline static std::string randomStdFrom(ushort length = 13);

    //! split a command line in arguments (double quotes protect the spaces)
    static QStringList splitArgs(const QString &args);

#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
    inline static QStringList parseCombinedArgString(const QString &program);
#endif

#ifdef __COMPUTE_IMMEDIATE_SPEED__
    inline static int immediateSpeedDuration();
    inline static int immediateSpeedDurationMs();
#endif

    inline static QString optionName(Opt key);
};

QString NgPost::quickJobName() { return tr(sQuickJobName); }
QString NgPost::folderMonitoringName() { return tr(sFolderMonitoringName); }


std::string NgPost::from() const
{
    if (_genFrom || _from.empty())
        return randomStdFrom();
    else
        return _from;
}

bool NgPost::removeRarRootFolder() const { return _rarNoRootFolder; }
bool NgPost::tryResumePostWhenConnectionLost() const { return _tryResumePostWhenConnectionLost; }
ushort NgPost::waitDurationBeforeAutoResume() const { return _waitDurationBeforeAutoResume; }

QString NgPost::groups() const { return _grpList.join(","); }

QStringList NgPost::getPostingGroups() const
{
    if (_groupPolicy == GROUP_POLICY::EACH_POST && _nbGroups > 1)
        return QStringList(_grpList.at(std::rand() % _nbGroups));
    else
        return _grpList;
}

bool NgPost::groupPolicyPerFile() const { return _groupPolicy == GROUP_POLICY::EACH_FILE; }

#ifdef __USE_TMP_RAM__
bool   NgPost::useTmpRam() const { return _storage != nullptr; }
double NgPost::ramRatio() const { return _ramRatio; }
#endif

bool NgPost::nzbCheck() const { return _nzbCheck != nullptr; }

// check the program name only (not the folders): "C:/parpar-tools/par2.exe" is not ParPar
inline QString NgPost::par2ProgramName() const
{
    return _par2Path.mid(qMax(_par2Path.lastIndexOf('/'), _par2Path.lastIndexOf('\\')) + 1).toLower();
}
inline bool NgPost::useParPar() const { return par2ProgramName().contains("parpar"); }
inline bool NgPost::useMultiPar() const { return par2ProgramName().contains("par2j"); }


const std::string &NgPost::aticleSignature() { return sArticleIdSignature; }
const char *NgPost::appName() { return sAppName; }

int NgPost::errCode() const     { return static_cast<int>(_err); }

int NgPost::nbThreads() const { return _nbThreads; }
int NgPost::getSocketTimeout() const { return _socketTimeOut; }
QString NgPost::nzbPath() const
{
#if defined(WIN32) || defined(__MINGW64__)
    if (_nzbPath.isEmpty())
        return _nzbName;
    else
        return QString("%1\\%2").arg(_nzbPath).arg(_nzbName);
#else
    return QString("%1/%2").arg(_nzbPath).arg(_nzbName);
#endif
}

bool NgPost::removeNntpServer(NntpServerParams *server){ return _nntpServers.removeOne(server); }

QString NgPost::versionLabel() { return sStage.isEmpty() ? sVersion : QString("%1 %2").arg(sVersion, sStage); }
const QString &NgPost::supportUrl() { return sSupportURL; }
const QString &NgPost::asciiArt()   { return sNgPostASCII; }

QString NgPost::asciiArtWithVersion()
{
    return QString("%1                    %2 v%3\n").arg(sNgPostASCII, sAppName, versionLabel());
}

QList<QString> NgPost::languages() const{ return _translators.keys(); }

bool NgPost::isPosting() const { return _activeJob != nullptr; }
bool NgPost::hasPostingJobs() const { return (_activeJob || _pendingJobs.size()) ? true : false;}

bool NgPost::debugMode() const     { return _debug != 0; }
bool NgPost::debugFull() const     { return _debug == 2; }
void NgPost::setDebug(ushort level){ _debug = level; }

bool NgPost::dispPostingFile() const { return _dispFilesPosting; }


qint64 NgPost::articleSize()  { return sArticleSize; }
const QString &NgPost::space(){ return sSpace; }



QString NgPost::randomFrom(ushort length) const { return QString::fromStdString(randomStdFrom(length));}

std::string NgPost::randomStdFrom(ushort length) {
    size_t nbLetters = sRandomAlphabet.length();
    std::string randomFrom;
    randomFrom.reserve(length+sArticleIdSignature.length()+5);
    for (size_t i = 0 ; i < length ; ++i)
        randomFrom.push_back(sRandomAlphabet.at(std::rand()%nbLetters));
    randomFrom.push_back('@');
    randomFrom.append(sArticleIdSignature);
    randomFrom.append(".com");

    return randomFrom;
}

#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
QStringList NgPost::parseCombinedArgString(const QString &program)
{
    // from Qt old code (https://code.woboq.org/qt5/qtbase/src/corelib/io/qprocess.cpp.html#_ZL22parseCombinedArgStringRK7QString)
    // cf https://forum.qt.io/topic/116527/deprecation-of-qprocess-start-and-execute-without-argument-list
    QStringList args;
    QString tmp;
    int quoteCount = 0;
    bool inQuote = false;
    // handle quoting. tokens can be surrounded by double quotes
    // "hello world". three consecutive double quotes represent
    // the quote character itself.
    for (int i = 0; i < program.size(); ++i) {
        if (program.at(i) == QLatin1Char('"')) {
            ++quoteCount;
            if (quoteCount == 3) {
                // third consecutive quote
                quoteCount = 0;
                tmp += program.at(i);
            }
            continue;
        }
        if (quoteCount) {
            if (quoteCount == 1)
                inQuote = !inQuote;
            quoteCount = 0;
        }
        if (!inQuote && program.at(i).isSpace()) {
            if (!tmp.isEmpty()) {
                args += tmp;
                tmp.clear();
            }
        } else {
            tmp += program.at(i);
        }
    }
    if (!tmp.isEmpty())
        args += tmp;
    return args;
}
#endif

void NgPost::enableAutoPacking(bool enable)
{
    _packAuto = enable;
    if (enable)
    {
        for (auto it = _packAutoKeywords.cbegin(), itEnd = _packAutoKeywords.cend(); it != itEnd; ++it)
        {
            QString keyWord = (*it).toLower();
            if (keyWord == sOptionNames[Opt::COMPRESS])
                _doCompress   = true;
            else if (keyWord == sOptionNames[Opt::GEN_NAME])
                _genName      = true;
            else if (keyWord == sOptionNames[Opt::GEN_PASS])
                _genPass      = true;
            else if (keyWord == sOptionNames[Opt::GEN_PAR2])
                _doPar2      = true;
        }

#ifdef __USE_HMI__
        if (!_hmi && !_quiet)
#else
        if (!_quiet)
#endif
            _log(tr("PACKing auto using: %1").arg(_packAutoKeywords.join(", ").toUpper()));
    }
    else
    {
        _doCompress   = true;
        _genName      = true;
        _genPass      = true;
        _doPar2       = true;
    }
}

#ifdef __COMPUTE_IMMEDIATE_SPEED__
int NgPost::immediateSpeedDuration() { return sImmediateSpeedDurationMs / 1000; }
int NgPost::immediateSpeedDurationMs(){ return sImmediateSpeedDurationMs; }
#endif

QString NgPost::optionName(NgPost::Opt key) {return sOptionNames.value(key, "");}

QString NgPost::desc(bool useHTML)
{
    QString desc;
    if (useHTML)
        desc = QString("%1 %2<br/>%3<br/><br/>%4<ul><li>%5</li><li>%6</li><li>%7</li><li>%8</li><li>%9</li><li>%10</li><li>%11</li></ul>%12<br/>");
    else
        desc = QString("%1 %2\n%3\n\n%4\n    - %5\n    - %6\n    - %7\n    - %8\n    - %9\n    - %10\n    - %11\n%12\n");
    return desc.arg(sAppName).arg(
            tr("is a CMD/GUI Usenet binary poster developped in C++11/Qt5:")).arg(
            tr("It is designed to be as fast as possible and offer all the main features to post data easily and safely.")).arg(
            tr("Here are the main features and advantages of ngPost:")).arg(
            tr("compress (using your external rar binary) and generate the par2 before posting!")).arg(
            tr("scan folder(s) and post each file/folder individually after having them compressed")).arg(
            tr("monitor folder(s) to post each new file/folder individually after having them compressed")).arg(
            tr("auto delete files/folders once posted (only in command line with --auto or --monitor)")).arg(
            tr("generate the nzb")).arg(
            tr("invisible mode: full article obfuscation, unique feature making all Articles completely unrecognizable without the nzb")).arg(
            "...").arg(
            tr("for more details, cf %1").arg(
                    useHTML ? "<a href=\"https://github.com/thenormal/ngPost-Deluxe/\">https://github.com/thenormal/ngPost-Deluxe</a>"
                            : "https://github.com/thenormal/ngPost-Deluxe"));
}

#endif // NGPOST_H
