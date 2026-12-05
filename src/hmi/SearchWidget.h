#ifndef SEARCHWIDGET_H
#define SEARCHWIDGET_H

#include <QHash>
#include <QWidget>
#include "utils/Newznab.h"

class NgPost;
class QCheckBox;
class QComboBox;
class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

/*!
 * \brief Page Search: finds posts on Usenet with the indexers (Newznab API) and saves their NZB file.
 * ngPost does not download: the NZB is saved in a folder, and can be opened with its program (SABnzbd, NZBGet...).
 */
class SearchWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SearchWidget(NgPost *ngPost, QWidget *parent = nullptr);

    void reloadIndexers();   //!< the indexers changed (page Servers)
    void retranslate();
    void refreshColors();
    void focusSearch();

signals:
    void addIndexerRequested();
    void settingsChanged();  //!< folder of the NZB or "open after saving"

private:
    enum Column {COL_TITLE = 0, COL_SIZE, COL_AGE, COL_CATEGORY, COL_FILES, COL_GROUP, NB_COLUMNS};

    void _search(bool more);
    void _onSearchDone(const Newznab::Page &page);
    void _saveSelected();
    void _fillCategories();
    void _updateButtons();
    void _setStatus(const QString &text, int role = 0); //!< role: 0 normal, 1 ok, 2 error
    QString _folder() const;
    const Newznab::Indexer *_currentIndexer() const;
    static QString _age(const QDateTime &date);

    NgPost        *_ngPost;
    NewznabClient *_client;
    QList<Newznab::Indexer>                  _active;    //!< the enabled indexers with an address and a key
    QHash<QString, QList<Newznab::Category>> _caps;      //!< categories of each indexer (asked once)
    QList<Newznab::Result>                   _results;
    QString _query;          //!< the search shown
    int     _category = 0;
    int     _total    = -1;
    int     _pendingSaves = 0;
    int     _savedOk = 0;
    QString _lastSaved, _lastSaveError;
    bool    _searching = false;
    int     _statusRole = 0;

    QLabel       *_title, *_subtitle;
    QFrame       *_guide;
    QLabel       *_guideTitle, *_guideText;
    QPushButton  *_guideButton;
    QWidget      *_main;
    QComboBox    *_indexerCB, *_categoryCB;
    QLineEdit    *_queryEdit;
    QPushButton  *_searchButton;
    QLabel       *_status;
    QTableWidget *_table;
    QPushButton  *_moreButton, *_saveButton, *_folderButton;
    QLabel       *_folderLbl;
    QCheckBox    *_openCB;
};

#endif // SEARCHWIDGET_H
