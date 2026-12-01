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

#ifndef NZBCHECK_H
#define NZBCHECK_H
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTextStream>
#include <QTimer>
#include <QElapsedTimer>
#include "ArticleChecker.h"
struct NntpServerParams;

#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
    #define MB_FLUSH flush
#else
    #define MB_FLUSH Qt::flush
#endif

/*!
 * \brief Command line check of an nzb (--check): are its Articles on the servers?
 * Uses the servers marked "nzbCheck" (all the enabled servers if none is marked).
 * The exit code is the number of Articles that are missing or could not be checked.
 */
class NzbCheck : public QObject
{
    Q_OBJECT

public:
    NzbCheck();
    ~NzbCheck();

    int  parseNzb(const QString &nzbPath); //!< number of Articles, < 0 on error
    void checkPost(const QList<NntpServerParams*> &nntpServers);

    void setDispProgressBar(bool display) { _dispProgressBar = display; }
    void setQuiet(bool quiet) { _quietMode = quiet; }
    void setDebug(ushort level) { _debug = level; }

    //! missing in the nzb + missing on the servers + not checked
    int nbMissingArticles() const { return _nbMissingInNzb + _nbMissing + _nbUnchecked; }

    //! the Message-IDs of an nzb (without < >); \a missingInNzb: Articles announced by the subjects but absent
    static bool readNzb(const QString &nzbPath, QStringList &msgIds, int &missingInNzb, QString &error,
                        QStringList *problems = nullptr);
    //! one file of an nzb: its subject, its Message-IDs, the Articles announced by the subject but absent
    struct NzbFile { QString subject; QStringList msgIds; int missingInNzb = 0; QString name() const; };
    static bool readNzbFiles(const QString &nzbPath, QList<NzbFile> &files, QString &error);
    //! the servers used to check: the ones marked "nzbCheck" (enabled or not: a server can be used only to check),
    //! or all the enabled ones if none is marked
    static QList<NntpServerParams*> checkServers(const QList<NntpServerParams*> &servers);

private slots:
    void onFinished();
    void onRefreshProgressBar();

private:
    QString        _nzbPath;
    QStringList    _msgIds;
    QTextStream    _cout;
    QTextStream    _cerr;
    int            _nbMissingInNzb = 0;
    int            _nbMissing      = 0;
    int            _nbUnchecked    = 0;
    ushort         _debug          = 0;
    bool           _dispProgressBar = false;
    bool           _quietMode      = false;
    QTimer         _progressTimer;
    QElapsedTimer  _timeStart;
    ArticleChecker _checker;

    static const int sRefreshRate   = 200;
    static const int sProgressWidth = 50;
};

#endif // NZBCHECK_H
