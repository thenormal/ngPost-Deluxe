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
#include "AvailabilityMonitor.h"
#include "ArticleChecker.h"
#include "NzbCheck.h"
#include "NgPost.h"
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QRegularExpression>
#include <algorithm>

AvailabilityMonitor::AvailabilityMonitor(NgPost *ngPost) : QObject(), _ngPost(ngPost)
{
    _timer.setSingleShot(true);
    connect(&_timer, &QTimer::timeout, this, &AvailabilityMonitor::onTimer);
    _guard.setInterval(2000);
    connect(&_guard, &QTimer::timeout, this, &AvailabilityMonitor::onGuard);
}

AvailabilityMonitor::~AvailabilityMonitor()
{
    abort();
}

void AvailabilityMonitor::setPeriodic(bool on)
{
    if (!on)
        _timer.stop();
    else if (!_timer.isActive())
        _timer.start(FIRST_PASS_DELAY_MS);
}

void AvailabilityMonitor::onTimer()
{
    runNow(false, MAX_POSTS_PER_PASS);
    _timer.start(PASS_INTERVAL_MS);
}

QStringList AvailabilityMonitor::sample(const QStringList &ids, int max)
{
    if (max <= 0 || ids.size() <= max)
        return ids;
    QStringList out;
    out.reserve(max);
    // spread over the whole post: the first and the last Articles are always in it
    for (int i = 0; i < max; ++i)
        out << ids.at(static_cast<int>(static_cast<qint64>(i) * (ids.size() - 1) / (max - 1)));
    out.removeDuplicates();
    return out;
}

QList<AvailabilityMonitor::Post> AvailabilityMonitor::duePosts(int max, bool ignoreInterval) const
{
    QList<Post> posts;
    const QString path = _ngPost->historyFile();
    QFile file(path);
    if (path.isEmpty() || !file.open(QIODevice::ReadOnly | QIODevice::Text))
        return posts;
    const QString sep = _ngPost->historyFieldSeparator();
    const QDateTime now = QDateTime::currentDateTime();
    const int days = _ngPost->_checkOldDays;
    QHash<QString, int> byNzb; // a post posted again: only its last line is checked
    for (const QString &line : QString::fromUtf8(file.readAll()).split('\n'))
    {
        const QStringList f = line.split(sep);
        if (f.size() <= NgPost::HISTORY_COL_NZB)
            continue;
        Post p;
        p.date = f.at(NgPost::HISTORY_COL_DATE).trimmed();
        QDateTime posted = QDateTime::fromString(p.date, "yyyy/MM/dd hh:mm:ss");
        if (!posted.isValid())
            continue; // header, or a line written by an other program
        p.name    = f.at(NgPost::HISTORY_COL_NAME).trimmed();
        p.nzbPath = QDir::fromNativeSeparators(f.at(NgPost::HISTORY_COL_NZB).trimmed());
        p.verified = f.value(NgPost::HISTORY_COL_VERIFIED).trimmed();
        QDateTime last = QDateTime::fromString(f.value(NgPost::HISTORY_COL_LAST_CHECK).trimmed(), "yyyy/MM/dd hh:mm:ss");
        p.last = last.isValid() ? last : posted;
        if (p.nzbPath.isEmpty())
            continue;
        auto it = byNzb.find(p.nzbPath);
        if (it != byNzb.end())
            posts[it.value()] = p;
        else
        {
            byNzb.insert(p.nzbPath, posts.size());
            posts << p;
        }
    }
    QList<Post> due;
    for (const Post &p : posts)
        if ((ignoreInterval || p.last.daysTo(now) >= days) && QFileInfo(p.nzbPath).isFile())
            due << p;
    std::stable_sort(due.begin(), due.end(), [](const Post &a, const Post &b) { return a.last < b.last; });
    if (max > 0 && due.size() > max)
        due = due.mid(0, max);
    return due;
}

bool AvailabilityMonitor::runNow(bool ignoreInterval, int max)
{
    if (_running || _ngPost->isPosting())
        return false;
    _queue = duePosts(max, ignoreInterval);
    if (_queue.isEmpty())
        return false;
    _running       = true;
    _nbChecked     = 0;
    _nbWithMissing = 0;
    _alerts.clear();
    _ngPost->_logLevel(tr("Availability of the old posts: %1 post(s) to check").arg(_queue.size()), NgPost::LOG_PHASE);
    emit passStarted(_queue.size());
    _guard.start();
    _next();
    return true;
}

void AvailabilityMonitor::abort()
{
    if (!_running)
        return;
    _queue.clear();
    if (_checker)
        _checker->abort(); // onCheckerFinished ends the pass
    else
        _endPass();
}

void AvailabilityMonitor::onGuard()
{
    // a post started: it needs the connections of the servers
    if (_running && _ngPost->isPosting())
    {
        _ngPost->_logLevel(tr("Availability of the old posts: stopped, a post starts"), NgPost::LOG_WARN);
        abort();
    }
}

void AvailabilityMonitor::_next()
{
    while (!_queue.isEmpty())
    {
        _current = _queue.takeFirst();
        QStringList ids;
        int missingInNzb = 0;
        QString error;
        if (!NzbCheck::readNzb(_current.nzbPath, ids, missingInNzb, error) || ids.isEmpty())
        {
            _ngPost->_logLevel(tr("Availability of %1: %2").arg(_current.name).arg(error.isEmpty() ? tr("the NZB has no Article") : error),
                               NgPost::LOG_WARN);
            continue;
        }
        _checker = new ArticleChecker(this);
        _checker->setServers(NzbCheck::checkServers(_ngPost->_nntpServers));
        _checker->setDebug(_ngPost->debugMode());
        if (!_checker->hasServers())
        {
            _ngPost->_logLevel(tr("Availability of the old posts: no server to ask"), NgPost::LOG_WARN);
            delete _checker;
            _checker = nullptr;
            _queue.clear();
            break;
        }
        connect(_checker, &ArticleChecker::finished, this, &AvailabilityMonitor::onCheckerFinished, Qt::QueuedConnection);
        _checker->start(sample(ids, _ngPost->_checkOldSample));
        return;
    }
    _endPass();
}

void AvailabilityMonitor::onCheckerFinished()
{
    ArticleChecker *checker = _checker;
    _checker = nullptr;
    if (!checker)
        return;
    checker->deleteLater();
    const ArticleChecker::Result &res = checker->result();
    if (res.aborted)
    {
        _endPass();
        return;
    }
    const int total = res.total;
    if (res.missing.isEmpty() && !res.unchecked.isEmpty())
    {   // nothing is known: the line is not changed, the post stays due
        _ngPost->_logLevel(tr("Availability of %1: %2 Article(s) on %3 could not be checked").arg(_current.name)
                           .arg(res.unchecked.size()).arg(total), NgPost::LOG_WARN);
        emit postChecked(_current.name, QString());
        _next();
        return;
    }
    ++_nbChecked;
    const int nbMissing = res.missing.size();
    const QString value = nbMissing ? QString("MISSING (%1/%2)").arg(nbMissing).arg(total) : QString("OK");
    const QString now = QDateTime::currentDateTime().toString("yyyy/MM/dd hh:mm:ss");
    _ngPost->setHistoryCheck(_current.nzbPath, _current.date, value, now);
    if (nbMissing)
    {
        ++_nbWithMissing;
        // warn when it starts to disappear, or when it gets worse
        static const QRegularExpression re("^MISSING \\((\\d+)/(\\d+)\\)");
        QRegularExpressionMatch m = re.match(_current.verified);
        const bool worse = !m.hasMatch()
                || static_cast<double>(nbMissing) / total > m.captured(1).toDouble() / qMax(1., m.captured(2).toDouble());
        const QString line = tr("%1: %2 of %3 Articles checked are missing").arg(_current.name).arg(nbMissing).arg(total);
        _ngPost->_logLevel(tr("Availability of %1").arg(line), NgPost::LOG_WARN);
        if (worse)
            _alerts << line;
    }
    else
        _ngPost->_logLevel(tr("Availability of %1: the %2 Articles checked are on the server").arg(_current.name).arg(total), NgPost::LOG_OK);
    emit postChecked(_current.name, value);
    _next();
}

void AvailabilityMonitor::_endPass()
{
    if (!_running)
        return;
    _running = false;
    _guard.stop();
    _ngPost->_logLevel(tr("Availability of the old posts: %1 post(s) checked, %2 with missing Articles").arg(_nbChecked).arg(_nbWithMissing),
                       _nbWithMissing ? NgPost::LOG_WARN : NgPost::LOG_OK);
    if (!_alerts.isEmpty())
        _ngPost->_notifier.sendAlert(tr("Posts disappearing from the servers"), _alerts.join("\n"));
    _ngPost->historyChangedOutside();
    emit passFinished(_nbChecked, _nbWithMissing);
}
