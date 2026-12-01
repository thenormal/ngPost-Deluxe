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
#ifndef AVAILABILITYMONITOR_H
#define AVAILABILITYMONITOR_H

#include <QObject>
#include <QTimer>
#include <QDateTime>
#include <QStringList>
#include <QList>

class NgPost;
class ArticleChecker;

/*!
 * \brief Checks again, from time to time, that the old posts of the history are still on the servers.
 * A post is due when its last check (or its post, if never checked) is older than check_old_days.
 * Only a sample of its Articles is asked (check_old_sample, 0: all), with the servers used to verify.
 * The result goes in the history (columns "verified" and "last check"); a post that starts to disappear is
 * written in the log and notified. It runs only when no post is being uploaded, and stops when one starts.
 */
class AvailabilityMonitor : public QObject
{
    Q_OBJECT

public:
    struct Post {
        QString   date;      //!< as written in the history (identifies the line)
        QString   name;
        QString   nzbPath;
        QString   verified;  //!< previous result
        QDateTime last;      //!< last check, or the date of the post
    };

    static constexpr int FIRST_PASS_DELAY_MS = 5 * 60 * 1000;
    static constexpr int PASS_INTERVAL_MS    = 60 * 60 * 1000;
    static constexpr int MAX_POSTS_PER_PASS  = 10; //!< automatic passes (the manual ones check every due post)

    explicit AvailabilityMonitor(NgPost *ngPost);
    ~AvailabilityMonitor() override;

    void setPeriodic(bool on);       //!< passes from time to time (GUI, watched folders)
    //! starts a pass now: the posts due (or all of them with \a ignoreInterval), at most \a max (0: no limit);
    //! false if there is nothing to check, a pass runs or a post is uploaded
    bool runNow(bool ignoreInterval, int max = 0);
    bool isRunning() const { return _running; }
    void abort();

    int nbChecked() const { return _nbChecked; }
    int nbWithMissing() const { return _nbWithMissing; }

    QList<Post> duePosts(int max, bool ignoreInterval = false) const;
    //! \a max Message-IDs spread over the whole list (all of them if \a max <= 0 or the list is shorter)
    static QStringList sample(const QStringList &ids, int max);

signals:
    void passStarted(int nbPosts);
    void postChecked(const QString &name, const QString &result);
    void passFinished(int nbChecked, int nbWithMissing);

private slots:
    void onTimer();
    void onGuard();
    void onCheckerFinished();

private:
    void _next();
    void _endPass();

    NgPost         *_ngPost;
    QTimer          _timer;
    QTimer          _guard;
    ArticleChecker *_checker = nullptr;
    QList<Post>     _queue;
    Post            _current;
    bool            _running = false;
    int             _nbChecked = 0;
    int             _nbWithMissing = 0;
    QStringList     _alerts;
};

#endif // AVAILABILITYMONITOR_H
