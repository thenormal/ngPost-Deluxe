//========================================================================
//
// ngPost Deluxe: persistent queue of the posts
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

#ifndef POSTQUEUE_H
#define POSTQUEUE_H

#include <QString>
#include <QList>
#include <QStringList>
#include <QJsonObject>
#include "RepostInfo.h"
class QLockFile;

/*!
 * \brief The posts that are not finished, saved in a json file (ngPost_queue.json next to the config)
 * so they can be posted again after the program has been closed or has crashed.
 *
 * Each entry is a json object with an "id" and a "state":
 *  - "waiting": a post (in the queue or being posted). It is posted again from the beginning,
 *    with its "priority" ("low", "normal", "high") and "paused" (true: it waits until the user resumes it).
 *    The entries are in the order the posts start (the one being posted first).
 *  - "missing": a post that ended with Articles that couldn't be posted (key "missing": RepostInfo)
 * The file is rewritten atomically on each change and removed when the queue is empty.
 * A lock file prevents two instances of ngPost from using the same queue.
 * Only used from the main thread.
 */
class PostQueue
{
public:
    static constexpr const char *sStateWaiting = "waiting";
    static constexpr const char *sStateMissing = "missing";

    PostQueue();
    ~PostQueue();
    PostQueue(const PostQueue &) = delete;
    PostQueue &operator=(const PostQueue &) = delete;

    //! loads the queue and locks it. Returns false (with an error) if it can't be used.
    bool open(const QString &path, QString &error);
    inline bool isOpen() const { return _isOpen; }
    inline const QString &path() const { return _path; }

    inline const QList<QJsonObject> &entries() const { return _entries; }
    inline int size() const { return _entries.size(); }

    void put(const QJsonObject &entry); //!< add (at the end) or replace the entry with the same id
    void remove(const QString &id);
    //! the entries of these ids first, in this order (the other ones after them, in their order)
    void reorder(const QStringList &ids);
    void clear();

    //! many changes in a row (a long list of Auto Posting): the file is written once, at the end of the last batch
    void beginBatch();
    void endBatch();
    inline bool inBatch() const { return _batchDepth > 0; }

    //! RAII: beginBatch() / endBatch() (the file is written even when the work stops early)
    class Batch
    {
    public:
        explicit Batch(PostQueue *queue) : _queue(queue) { if (_queue) _queue->beginBatch(); }
        ~Batch() { if (_queue) _queue->endBatch(); }
        Batch(const Batch &) = delete;
        Batch &operator=(const Batch &) = delete;
    private:
        PostQueue *_queue;
    };

    static QString newId();

    static QJsonObject repostToJson(const RepostInfo &info);
    static RepostInfo  repostFromJson(const QJsonObject &obj);

private:
    bool _save();

    QString            _path;
    QLockFile         *_lock;
    bool               _isOpen;
    QList<QJsonObject> _entries;
    int                _batchDepth = 0;
    bool               _dirty      = false; //!< (batch) something changed: the file is written at the end
};

#endif // POSTQUEUE_H
