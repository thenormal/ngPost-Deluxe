#ifndef AFTERPOST_H
#define AFTERPOST_H

#include <QHash>
#include <QList>
#include <QNetworkAccessManager>
#include <QObject>
#include <QUrl>
#include "Downloader.h"

class QTimer;

/*!
 * \brief What happens to the NZB file once a post is complete: a copy in a folder, a sending to an address
 * (HTTP POST or FTP) and a sending to SABnzbd or NZBGet.
 *
 * The NZB file in the folder of the NZB files is never touched: the destinations get copies.
 * A sending that fails is tried again by itself (after 30 s, 2 min and 10 min); after the last one, failed()
 * comes with final = true. The command line waits for the end of the sendings (tries included) before closing.
 */
class AfterPost : public QObject
{
    Q_OBJECT

public:
    enum class Dest { FOLDER, URL, PROGRAM };

    struct Settings {
        bool                copy = false;   //!< copy in a folder
        QString             folder;
        bool                upload = false; //!< HTTP POST (field "file") or FTP
        QUrl                url;
        bool                send = false;   //!< to SABnzbd or NZBGet
        Downloader::Program program;        //!< with the category to give (empty: the default one of the program)

        bool hasDestination() const { return copy || upload || send; }
    };

    explicit AfterPost(QObject *parent = nullptr);

    void setUserAgent(const QString &agent);
    //! delays before the tries again (default 30 s, 2 min, 10 min); NGPOST_AFTER_RETRY_MS changes them all (tests)
    void setRetryDelays(const QList<int> &ms) { _delays = ms; }

    //! sends the NZB to every destination that is on; returns their number (0: nothing to do)
    int deliver(const QString &nzbPath, int postId, const Settings &settings);

    int pending() const { return _jobs.size(); } //!< sendings not finished (running or waiting to try again)

    static QString destName(Dest dest, const Settings &settings); //!< "folder X", "address Y" (no password), "SABnzbd Z"
    //! copies the file in the folder (created if needed), never over another file: "name (2).nzb"...
    //! It is written as name.nzb.part then renamed, so a program watching the folder never takes it half written.
    static bool copyToFolder(const QString &nzbPath, const QString &folder, QString *dest, QString *error);
    static QString safeUrl(const QUrl &url); //!< the address without the user and the password

signals:
    void delivered(int postId, const QString &nzbPath, const QString &dest);
    //! final: no more tries (else nextSec: the next try in so many seconds)
    void failed(int postId, const QString &nzbPath, const QString &dest, const QString &error, bool final, int nextSec);
    void idle(); //!< nothing pending anymore

private:
    struct Job {
        int      postId = -1;
        QString  nzbPath;
        Dest     dest = Dest::FOLDER;
        Settings settings;
        int      tries = 0;
        QTimer  *timer = nullptr; //!< waiting to try again
        bool     running = false;
    };

    void _run(int id);
    void _done(int id, const QString &error);
    void _upload(int id);

    QNetworkAccessManager _netMgr;
    DownloaderClient     *_sender;
    QHash<int, Job>       _jobs;
    int                   _nextId = 1;
    QList<int>            _delays;
    QString               _userAgent;
};

#endif // AFTERPOST_H
