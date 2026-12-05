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
#ifndef NZBCHECKDIALOG_H
#define NZBCHECKDIALOG_H

#include <QDialog>
#include <QElapsedTimer>
#include <QTimer>
#include "NzbCheck.h"

class NgPost;
class ArticleChecker;
class QLabel;
class QPushButton;
class QCheckBox;
class QProgressBar;
class QTableWidget;

/*!
 * \brief "Check an NZB": asks the servers (the ones used to verify) for the Articles of any NZB and shows how much of
 * it is still available, file by file. An NZB file can be dropped on it.
 */
class NzbCheckDialog : public QDialog
{
    Q_OBJECT

public:
    NzbCheckDialog(NgPost *ngPost, QWidget *parent = nullptr);
    void setNzb(const QString &path); //!< shows the file and starts the check

    static constexpr int QUICK_SAMPLE = 200;

protected:
    void dragEnterEvent(QDragEnterEvent *e) override;
    void dropEvent(QDropEvent *e) override;
    void closeEvent(QCloseEvent *e) override;

private slots:
    void onChoose();
    void onCheck();
    void onStop();
    void onProgress(int done, int total, int missing);
    void onFinished();
    void _updateProgress(); //!< every second: the numbers, the time left, the waiting for the server

private:
    void _showFiles(bool withResult);
    static QString _percent(int found, int total);
    static QString _duration(qint64 seconds); //!< "40 s", "3 min 05 s"
    void _resetTitle();

    NgPost         *_ngPost;
    QString         _path;
    QList<NzbCheck::NzbFile> _files;
    int             _missingInNzb = 0;
    ArticleChecker *_checker = nullptr;
    QSet<QString>   _missing, _unchecked, _asked;
    QTimer          _tick;           //!< refreshes the progress while the check runs
    QElapsedTimer   _elapsed;        //!< since the start of the check
    QElapsedTimer   _sinceAnswer;    //!< since the last answer of a server
    QString         _baseTitle;
    QString         _servers;
    int             _done = 0, _total = 0;

    QLabel       *_pathLbl;
    QPushButton  *_chooseButton;
    QCheckBox    *_quickCB;
    QPushButton  *_checkButton;
    QPushButton  *_stopButton;
    QProgressBar *_progress;
    QLabel       *_result;
    QTableWidget *_table;
};

#endif // NZBCHECKDIALOG_H
