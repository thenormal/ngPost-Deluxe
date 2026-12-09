#ifndef SEARCHWIDGET_H
#define SEARCHWIDGET_H

#include <QHash>
#include <QWidget>
#include "utils/Newznab.h"
#include "utils/Downloader.h"
#include "utils/SavedSearches.h"
#include "utils/SearchHistory.h"
#include <QSet>

class NgPost;
class QCheckBox;
class QProgressBar;
class QMenu;
class QComboBox;
class QDoubleSpinBox;
class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

/*!
 * \brief Page Search: finds posts on Usenet with the indexers (Newznab API) and saves their NZB file.
 * One indexer or all of them together (the same post is shown once), filters, the requests left for the day,
 * and a check of the availability of a post on the servers of the program before it is saved.
 * ngPost does not download: the NZB is saved in a folder, and can be opened with its program (SABnzbd, NZBGet...).
 */
class SearchWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SearchWidget(NgPost *ngPost, QWidget *parent = nullptr);
    ~SearchWidget() override;

    void reloadIndexers();   //!< the indexers changed (page Servers)
    void reloadHistory();     //!< the option "suggest the last searches" changed (Settings)
    void clearHistory();      //!< forgets the last searches (Settings)
    void reloadDownloaders(); //!< the download programs changed (page Servers)
    void retranslate();
    void refreshColors();
    void focusSearch();
    void openSaved(int id);   //!< a saved search is shown, with its new posts in bold
    int  freshCount() const;  //!< new posts of the saved searches, not opened yet

signals:
    void addIndexerRequested();
    void addDownloaderRequested();
    void viewNzbRequested(const QStringList &paths); //!< "View content": the saved NZB files are opened in the page NZB tools
    void settingsChanged();  //!< folder of the NZB or "open after saving"
    void freshChanged(int count);                          //!< new posts of the saved searches not opened
    void savedFound(int id, const QString &name, int count); //!< a check of a saved search found new posts

private:
    enum Column {COL_TITLE = 0, COL_SIZE, COL_AGE, COL_CATEGORY, COL_FILES, COL_GROUP, COL_INDEXER, NB_COLUMNS};

    //! what is known of one indexer for the search shown
    struct IndexerState {
        int             received = 0;   //!< results received (offset of the next page)
        int             total    = -1;
        QString         error;
        Newznab::Limits limits;
    };

    void _search(bool more);
    //! a new search: the indexers chosen (indexerName: the one of a saved search, empty: all), the text, the category, the filters
    void _startSearch(const QList<Newznab::Indexer> &indexers, const QString &indexerName, const QString &query,
                      int category, const Newznab::Filters &filters);
    void _setFilters(const Newznab::Filters &filters);  //!< in the boxes of the filters
    void _saveSearch();                                 //!< "Save this search"
    void _fillSavedMenu();
    void _updateSaved();                                //!< text of the button of the saved searches, badge
    void _onSearchDone(const Newznab::Page &page);
    void _rebuildTable();
    void _updateStatus();
    void _saveSelected(bool view = false);
    void _checkSelected();
    void _sendSelected(const Downloader::Program &program); //!< NZB of the selected posts sent to SABnzbd / NZBGet
    void _sendFile(const QString &tag, const QString &path);  //!< the NZB of a job is here: sent to its program
    void _sendDone(const QString &tag, const QString &error); //!< one NZB sent (or not)
    void _updateSendButton();
    QString _tmpDir();                                        //!< NZB files got for a check or a sending
    void _saveDone(const QString &path, const QString &error); //!< one NZB saved (or not)
    void _saveFinished();                                      //!< all the NZB asked are saved: message
    void _fillCategories();
    void _updateButtons();
    void _updateFiltersButton();
    void _setStatus(const QString &text, int role = 0); //!< role: 0 normal, 1 ok, 2 error
    QString _folder() const;
    Newznab::Filters _filters() const;
    QList<Newznab::Indexer> _selectedIndexers() const;    //!< the chosen one, or all
    const Newznab::Indexer *_indexer(const QString &name) const;
    QList<int> _selectedResults() const;                   //!< indexes in _results
    static QString _age(const QDateTime &date);

    NgPost        *_ngPost;
    NewznabClient *_client;
    QList<Newznab::Indexer>                  _active;    //!< the enabled indexers with an address and a key
    QHash<QString, QList<Newznab::Category>> _caps;      //!< categories of each indexer (asked once)
    QHash<QString, IndexerState>             _states;    //!< indexers of the search shown
    QHash<QString, Newznab::Limits>          _limits;    //!< last limits known of each indexer (session)
    QList<Newznab::Result>                   _results;
    QString _query;          //!< the search shown
    int     _category = 0;
    QString _shownIndexer;   //!< the indexer of the search shown (empty: all of them)
    int     _wantedCategory = 0; //!< category of a saved search, chosen in the list when the categories of the indexer arrive
    SavedSearches *_saved;
    SearchHistory  _history;                //!< the last texts searched (suggested in the search box)
    class QStringListModel *_historyModel = nullptr;
    void _fillHistory();                    //!< the suggestions follow the history and the option
    int     _openedSaved = 0;    //!< the saved search shown (its posts are marked seen when the search is over)
    QSet<QString> _highlight;    //!< keys of the new posts of the saved search shown (in bold)
    Newznab::Filters _searchFilters; //!< the filters sent with the search shown
    int     _pendingSearches = 0;
    int     _pendingSaves = 0;
    int     _savedOk = 0;
    QString _lastSaved, _lastSaveError;
    bool    _viewAfterSave = false; //!< the save was asked by "View content"
    QStringList _savedPaths;        //!< the files saved by the current save
    int     _statusRole = 0;
    QString _checkTmpDir;    //!< NZB files saved for a check of the availability
    QHash<QString, QString> _checked; //!< address of the NZB => its file in _checkTmpDir (saved without asking the indexer again)
    QString _checkingUrl;
    bool    _gettingCheck = false; //!< the NZB of the availability check is being downloaded
    //! one NZB to send to a download program
    struct SendJob {
        QString             nzbUrl, title;
        Downloader::Program program;
    };
    DownloaderClient          *_sender;
    QList<Downloader::Program> _programs;    //!< the enabled download programs with an address
    QHash<QString, SendJob>    _sendJobs;    //!< tag => job
    int     _nextSendId = 0;
    int     _sentOk = 0;
    QString _lastSendError, _lastSentTo;

    QLabel         *_title, *_subtitle;
    QFrame         *_guide;
    QLabel         *_guideTitle, *_guideText;
    QPushButton    *_guideButton;
    QWidget        *_main;
    QComboBox      *_indexerCB, *_categoryCB;
    QLineEdit      *_queryEdit;
    QPushButton    *_searchButton, *_filtersButton;
    QWidget        *_filtersBox;
    QLabel         *_sizeLbl, *_sizeToLbl, *_ageLbl, *_groupLbl, *_filesLbl;
    QDoubleSpinBox *_minSizeSB, *_maxSizeSB;
    QSpinBox       *_maxAgeSB, *_minFilesSB;
    QLineEdit      *_groupEdit;
    QPushButton    *_clearFiltersButton;
    QPushButton    *_savedButton, *_saveSearchButton;
    QMenu          *_savedMenu;
    QLabel         *_everyLbl;
    QSpinBox       *_everySB;
    QLabel         *_status, *_limitsLbl;
    QProgressBar   *_busyBar; //!< thin moving bar while the program waits for an indexer
    QTableWidget   *_table;
    QPushButton    *_moreButton, *_checkButton, *_saveButton, *_viewButton, *_folderButton, *_sendButton;
    QMenu          *_sendMenu;
    QLabel         *_folderLbl;
    QCheckBox      *_openCB;
};

#endif // SEARCHWIDGET_H
