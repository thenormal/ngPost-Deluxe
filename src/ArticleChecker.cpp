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

#include "ArticleChecker.h"
#include "NntpCheckCon.h"

ArticleChecker::ArticleChecker(QObject *parent) : QObject(parent)
{
    _waitTimer.setSingleShot(true);
    connect(&_waitTimer, &QTimer::timeout, this, &ArticleChecker::onStartRound);
    _watchdog.setInterval(2000);
    connect(&_watchdog, &QTimer::timeout, this, &ArticleChecker::onWatchdog);
}

ArticleChecker::~ArticleChecker()
{
    _killConnections();
}

void ArticleChecker::setServers(const QList<NntpServerParams*> &servers)
{
    _servers.clear();
    for (const NntpServerParams *srv : servers)
        if (srv && srv->nbCons > 0)
            _servers.append(*srv);
}

QString ArticleChecker::serverNames() const
{
    QStringList names;
    for (const NntpServerParams &srv : _servers)
        if (!names.contains(srv.host))
            names << srv.host;
    return names.join(", ");
}

void ArticleChecker::start(const QStringList &msgIds)
{
    _result = Result();
    _found.clear();
    _missing.clear();
    _roundIds.clear();
    for (const QString &id : msgIds)
    {
        QString clean = id.trimmed();
        if (clean.startsWith('<') && clean.endsWith('>'))
            clean = clean.mid(1, clean.size() - 2);
        if (!clean.isEmpty())
            _roundIds << clean;
    }
    _roundIds.removeDuplicates();
    _result.total = _roundIds.size();
    _running = true;
    if (_roundIds.isEmpty() || _servers.isEmpty())
    {
        if (_servers.isEmpty() && !_roundIds.isEmpty())
            _result.errors << tr("No server to check the Articles");
        _result.unchecked = _roundIds;
        _finish();
        return;
    }
    if (_waitMs > 0)
    {
        emit waiting(_waitMs / 1000);
        _waitTimer.start(_waitMs);
    }
    else
        onStartRound();
}

void ArticleChecker::abort()
{
    if (!_running)
        return;
    _result.aborted = true;
    _waitTimer.stop();
    _killConnections();
    _endRound();
}

void ArticleChecker::onStartRound()
{
    if (!_running)
        return;
    ++_result.rounds;
    _queue   = _roundIds;
    _pending.clear();
    _missing.clear();
    _nbDone  = 0;
    emit roundStarted(_result.rounds, _roundIds.size());
    emit progress(0, _roundIds.size(), 0);

    int nbCons = 0;
    for (const NntpServerParams &srv : _servers)
        nbCons += srv.nbCons;
    nbCons = qMin(nbCons, _roundIds.size());

    int nb = 0, id = 0;
    for (const NntpServerParams &srv : _servers)
    {
        for (int i = 0; i < srv.nbCons && nb < nbCons; ++i, ++nb)
        {
            NntpCheckCon *con = new NntpCheckCon(this, ++id, srv);
            connect(con, &NntpCheckCon::disconnected,    this, &ArticleChecker::onConnectionDone, Qt::QueuedConnection);
            connect(con, &NntpCheckCon::errorConnecting, this, &ArticleChecker::connectionError);
            _connections.insert(con);
            emit con->startConnection();
        }
    }
    _lastActivity.start();
    _watchdog.start();
}

QString ArticleChecker::nextArticle()
{
    _lastActivity.start();
    if (_queue.isEmpty())
        return QString();
    QString id = _queue.takeFirst();
    _pending.insert(id);
    return QString("<%1>").arg(id);
}

void ArticleChecker::articleAnswered(const QString &article, int code)
{
    _lastActivity.start();
    QString id = article.mid(1, article.size() - 2);
    if (!_pending.remove(id))
        return;
    ++_nbDone;
    if (code == 223)
        _found.insert(id);
    else if (code == 430)
        _missing.insert(id);
    else
        connectionError(tr("Unexpected answer to STAT: %1").arg(code)); // stays not checked
    emit progress(_nbDone, _roundIds.size(), _missing.size());
}

void ArticleChecker::connectionError(const QString &error)
{
    if (!_result.errors.contains(error))
    {
        _result.errors << error;
        emit logMessage(error);
    }
}

void ArticleChecker::log(const QString &msg)
{
    if (_debug)
        emit logMessage(msg);
}

void ArticleChecker::onConnectionDone(NntpCheckCon *con)
{
    if (!_connections.remove(con))
        return;
    con->deleteLater();
    if (_connections.isEmpty() && _running)
        _endRound();
}

void ArticleChecker::onWatchdog()
{
    if (_connections.isEmpty() || _lastActivity.elapsed() < STALL_TIMEOUT_MS)
        return;
    connectionError(tr("The server doesn't answer any more"));
    _killConnections();
    _endRound();
}

void ArticleChecker::_killConnections()
{
    _watchdog.stop();
    QSet<NntpCheckCon*> cons = _connections;
    _connections.clear();
    for (NntpCheckCon *con : cons)
    {
        disconnect(con, nullptr, this, nullptr);
        con->abortNow();
        con->deleteLater();
    }
}

void ArticleChecker::_endRound()
{
    if (!_running)
        return;
    _watchdog.stop();
    // what is not answered: missing or not checked, to ask again in the next round
    QStringList left;
    for (const QString &id : _roundIds)
        if (!_found.contains(id))
            left << id;
    _result.found = _found.size();

    if (!left.isEmpty() && !_result.aborted && _result.rounds < _tries)
    {
        _roundIds = left;
        emit logMessage(tr("%1 Article(s) not found yet: new check in %2 s (try %3 of %4)")
                        .arg(left.size()).arg(_waitMs / 1000).arg(_result.rounds + 1).arg(_tries));
        emit waiting(_waitMs / 1000);
        _waitTimer.start(_waitMs);
        return;
    }
    _result.missing.clear();
    _result.unchecked.clear();
    for (const QString &id : left)
    {
        if (_missing.contains(id))
            _result.missing << id;
        else
            _result.unchecked << id;
    }
    _finish();
}

void ArticleChecker::_finish()
{
    _running = false;
    _watchdog.stop();
    emit finished();
}
