//========================================================================
//
// Copyright (C) 2020 Matthieu Bruel <Matthieu.Bruel@gmail.com>
// This file is a part of ngPost : https://github.com/mbruel/ngPost
// ngPost Deluxe fork: https://github.com/thenormal/ngPost-Deluxe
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

#ifndef HISTORYWIDGET_H
#define HISTORYWIDGET_H

#include <QWidget>
#include <QDateTime>
#include <QList>
#include <QStringList>

class NgPost;
class QProgressDialog;
class QTableWidget;
class QLineEdit;
class QComboBox;
class QPushButton;
class QLabel;
class QStackedWidget;
class StatsWidget;

//! History page: the uploads recorded in the history file (POST_HISTORY or ngPost_history.csv)
class HistoryWidget : public QWidget
{
    Q_OBJECT

public:
    struct Entry {
        QDateTime date;
        QString   name;
        QString   size;
        double    bytes      = 0;
        QString   speed;
        double    speedBps   = 0;
        QString   archive;
        QString   pass;
        QString   groups;
        QString   from;
        QString   status;    //!< OK, ERRORS (n) or empty for the lines written by the original ngPost
        int       nbFiles    = -1;
        QString   duration;
        qint64    durationSec = -1;
        QString   nzbPath;
        QString   inputSize; //!< bytes of the original files (empty for the older lines)
        QString   servers;   //!< hosts used (empty for the lines written before 1.4)
        QString   options;   //!< compress, password, par2:10, keep or none (empty for the lines written before 1.4)
        QString   kind;      //!< quick, choose, scan, watch or cli (empty for the lines written before 1.4)
        QString   exactBytes; //!< exact size in bytes (empty for the lines written before 1.4: bytes comes from the rounded size)
        QStringList source;  //!< the original files (empty for the lines written before 1.6)
        QString   verified;  //!< OK, OK (n posted again), MISSING (n/N), NOT CHECKED (n/N), empty: not verified
        QDateTime lastCheck; //!< last check of the availability (invalid: never)
        QString   nzbSent;   //!< OK, FAILED, NOT SENT (post not complete), empty: nothing to send (lines before 1.7)
    };

    HistoryWidget(NgPost *ngPost, QWidget *parent = nullptr);

    void reload();       //!< read the history file again
    static QList<Entry> readEntries(NgPost *ngPost); //!< the entries of the history file (oldest first, as written)
    void showSearch(const QString &text);            //!< the list (not the statistics) with these words in the search box
    void openCheckNzb() { onCheckNzb(); }           //!< the window "Check an NZB"
    void checkAgain(const Entry &entry);             //!< asks the servers for the Articles of an entry again (same as the right click)
    void retranslate();
    void refreshColors(); //!< the theme changed: the colors of the Status column follow it

    static double parseSize(const QString &str);  //!< "12.34 MB" => bytes
    static double parseSpeed(const QString &str); //!< "62.45 MB/s" => bytes per second

signals:
    void postAgain(const QStringList &paths); //!< "Post again": the files of an entry go to Quick Post
    void reloaded();                          //!< the file was read again (a check changed a line...)

private slots:
    void onFilter();
    void onShowPasswords(bool show);
    void onContextMenu(const QPoint &pos);
    void onExport();
    void onOpenFile();
    void onCheckNzb(const QString &path = QString());

protected:
    void dragEnterEvent(QDragEnterEvent *e) override;
    void dropEvent(QDropEvent *e) override;

private:
    void _flash(QWidget *near, const QString &text);   //!< short message under a widget (tooltip)
    void _copyPassword(const Entry &entry);            //!< copies the password, or says that the post has none
    void _fillTable();
    void _writeNfoAgain(const Entry &entry);
    struct CheckOutcome {
        enum Kind { Failed, Ok, Missing, NotChecked, Stopped } kind = Failed; //!< Failed: the NZB can't be read or there is no server
        QString text;       //!< what is said to the user
        bool    fatal = false; //!< no use to try other posts (no server)
    };
    CheckOutcome _runCheck(const Entry &entry, QProgressDialog &progress, bool many, const QString &where);
    void _checkAgain(const Entry &entry);               //!< one post: the result is said at once
    void _checkMany(const QList<Entry> &entries);       //!< selected posts: one progress window, one summary
    QString _verifiedText(const QString &verified) const;
    QList<int> _visibleEntries() const;
    const Entry *_entryAt(int row) const;

    NgPost        *_ngPost;
    QList<Entry>   _entries;
    bool           _showPasswords;

    QLabel        *_title;
    QLabel        *_subtitle;
    QLabel        *_warning;
    QLineEdit     *_search;
    QComboBox     *_period;
    QPushButton   *_passButton;
    QPushButton   *_exportButton;
    QPushButton   *_openButton;
    QPushButton   *_checkNzbButton;
    QLabel        *_summary;
    QTableWidget  *_table;
    QLabel        *_emptyLbl;
    QPushButton   *_viewButtons[2];   //!< List | Statistics
    QStackedWidget *_views;
    StatsWidget   *_stats;

    enum Column {COL_DATE = 0, COL_NAME, COL_SIZE, COL_SPEED, COL_STATUS, COL_VERIFIED, COL_LAST_CHECK, COL_FILES, COL_DURATION,
                 COL_ARCHIVE, COL_PASS, COL_GROUPS, COL_FROM, COL_NZB_SENT, NB_COLUMNS};
};

#endif // HISTORYWIDGET_H
