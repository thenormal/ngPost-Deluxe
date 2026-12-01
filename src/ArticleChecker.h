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

#ifndef ARTICLECHECKER_H
#define ARTICLECHECKER_H

#include <QObject>
#include <QStringList>
#include <QSet>
#include <QList>
#include <QTimer>
#include <QElapsedTimer>
#include "nntp/NntpServerParams.h"

class NntpCheckCon;

/*!
 * \brief Asks news servers whether Articles exist (NNTP command STAT), with several connections.
 * Used to verify a post when its upload is finished, by "Check again" in the history and by --check.
 *
 * An Article is found when a server answers 223, missing when it answers 430. Any other answer, or a
 * connection that fails or stops answering, leaves the Article "not checked": it is never counted as found.
 * The missing and not checked Articles can be asked again after a wait (\a tries rounds): a new post may need
 * some time to reach another server.
 * All the servers share one list: each Article is asked to one server only in a round.
 * Everything runs in the thread of the object (sockets are asynchronous).
 */
class ArticleChecker : public QObject
{
    Q_OBJECT

public:
    struct Result {
        int         total     = 0;
        int         found     = 0;
        QStringList missing;      //!< Message-IDs the servers don't have
        QStringList unchecked;    //!< Message-IDs no server could answer for
        QStringList errors;       //!< connection problems (one line each, without repetitions)
        bool        aborted   = false;
        int         rounds    = 0;
        bool isComplete() const { return !aborted && missing.isEmpty() && unchecked.isEmpty() && total > 0; }
    };

    static constexpr int STALL_TIMEOUT_MS = 60000; //!< no answer at all for this time: the round stops

    explicit ArticleChecker(QObject *parent = nullptr);
    ~ArticleChecker() override;

    //! the servers to ask (the parameters are copied)
    void setServers(const QList<NntpServerParams*> &servers);
    //! \a tries rounds (at least 1); \a waitMs before the first round and between the rounds
    void setTries(int tries, int waitMs) { _tries = qMax(1, tries); _waitMs = qMax(0, waitMs); }
    void setDebug(bool debug) { _debug = debug; }

    bool hasServers() const { return !_servers.isEmpty(); }
    QString serverNames() const; //!< "host1, host2"

    //! starts the check of these Message-IDs (without < >); finished() is emitted at the end
    void start(const QStringList &msgIds);
    void abort(); //!< stops at once: what was not answered is "not checked"
    bool isRunning() const { return _running; }

    const Result &result() const { return _result; }
    int nbDone() const { return _nbDone; }       //!< answers in the current round
    int nbToDo() const { return _roundIds.size(); } //!< Articles of the current round
    int round() const { return _result.rounds; }
    bool isWaiting() const { return _waitTimer.isActive(); }

    // used by the connections (NntpCheckCon)
    QString nextArticle();                                 //!< "<id>", or a null string when there is no more
    void    articleAnswered(const QString &article, int code); //!< \a article as given by nextArticle()
    void    connectionError(const QString &error);
    bool    debugMode() const { return _debug; }
    void    log(const QString &msg);
    void    error(const QString &msg) { connectionError(msg); }

signals:
    void progress(int done, int total, int missing); //!< in the current round
    void roundStarted(int round, int nbArticles);
    void waiting(int seconds);                        //!< waiting before a round
    void logMessage(QString msg);
    void finished();

private slots:
    void onConnectionDone(NntpCheckCon *con);
    void onStartRound();
    void onWatchdog();

private:
    void _endRound();
    void _finish();
    void _killConnections();

    QList<NntpServerParams> _servers;
    int           _tries  = 1;
    int           _waitMs = 0;
    bool          _debug  = false;
    bool          _running = false;

    QStringList   _roundIds;  //!< Articles of the current round
    QStringList   _queue;     //!< not given yet to a connection
    QSet<QString> _pending;   //!< given to a connection, no answer yet
    QSet<QString> _found;
    QSet<QString> _missing;   //!< current round
    int           _nbDone = 0;

    QSet<NntpCheckCon*> _connections;
    QTimer        _waitTimer;
    QTimer        _watchdog;
    QElapsedTimer _lastActivity;
    Result        _result;
};

#endif // ARTICLECHECKER_H
