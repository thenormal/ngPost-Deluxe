#ifndef SAVEDSEARCHES_H
#define SAVEDSEARCHES_H

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include "Newznab.h"

/*!
 * \brief The saved searches of the page Search, checked again every few hours while the program is open.
 *
 * A saved search keeps its text, its indexer (or all), its category and its filters, and the posts already seen
 * (cf Newznab::postKey: the same post on two indexers counts once). At each check, the first page of the results
 * of each indexer is asked (one request for each indexer); the posts never seen are "new" until the search is opened.
 * The checks are made one after the other, never two at the same time.
 * They are saved in a json file next to the configuration (ngPost_searches.json): never exported with the settings.
 * No NZB is downloaded or sent by the checks.
 */
class SavedSearches : public QObject
{
    Q_OBJECT

public:
    struct Search {
        int              id = 0;
        QString          name;
        QString          indexer;      //!< display name of the indexer, empty: all the enabled indexers
        QString          query;
        int              category = 0;
        Newznab::Filters filters;
        QStringList      seen;         //!< keys of the posts already seen (the last ones only)
        QStringList      fresh;        //!< keys of the new posts not opened yet
        QDateTime        lastCheck;    //!< UTC
        QString          lastError;    //!< of the last check (empty: fine)

        QJsonObject toJson() const;
        static Search fromJson(const QJsonObject &o);
    };

    static constexpr int sDefaultHours = 6;
    static constexpr int sMaxSeen      = 3000;  //!< keys kept for each search

    explicit SavedSearches(QObject *parent = nullptr);

    void setFile(const QString &path);           //!< and loads it
    QString file() const { return _file; }
    bool save() const;
    void setUserAgent(const QString &agent) { _client->setUserAgent(agent); }
    void setTimeout(int ms) { _client->setTimeout(ms); }

    void setIndexers(const QList<Newznab::Indexer> &enabled); //!< the enabled indexers with an address and a key
    int  hours() const { return _hours; }
    void setHours(int hours);                    //!< 1 to 24

    const QList<Search> &searches() const { return _searches; }
    int  indexOf(int id) const;
    int  totalFresh() const;
    bool isChecking() const { return !_jobs.isEmpty() || _running.searchId; }

    //! the posts already shown are known: only the posts that come after are new
    int  add(Search search, const QList<Newznab::Result> &shown);
    void remove(int id);
    void rename(int id, const QString &name);
    //! the search is opened: its new posts are not new anymore, the posts shown are known
    void markSeen(int id, const QList<Newznab::Result> &shown = QList<Newznab::Result>());

    void start();                                //!< the checks are made when they are due (first one after a short time)
    void checkNow(int id = -1);                  //!< -1: all the searches
    void checkDue(const QDateTime &now = QDateTime::currentDateTimeUtc()); //!< the searches not checked since hours()

    //! new posts in the results: returns the keys never seen, and remembers them (seen and fresh)
    static QStringList addNew(Search &search, const QList<Newznab::Result> &results,
                              const QDateTime &now = QDateTime::currentDateTimeUtc());

signals:
    void changed();                              //!< list, names, new posts or state of a check
    void found(int id, const QString &name, int count); //!< new posts found by a check (count of this check)

private:
    struct Job {
        int              searchId = 0;
        Newznab::Indexer indexer;
    };
    void _queue(const Search &search);
    void _runNext();
    void _onSearchDone(const Newznab::Page &page);
    void _finishSearch(int id);

    NewznabClient          *_client;
    QTimer                  _timer;
    QString                 _file;
    QList<Search>           _searches;
    QList<Newznab::Indexer> _indexers;
    int                     _hours  = sDefaultHours;
    int                     _nextId = 1;
    QList<Job>              _jobs;
    Job                     _running;
    QHash<int, int>         _foundNow;   //!< search id => new posts of the check running
    QHash<int, QString>     _errorsNow;  //!< search id => error of the check running
    QHash<int, int>         _jobsLeft;   //!< search id => requests not answered yet
};

#endif // SAVEDSEARCHES_H
