#ifndef NEWZNAB_H
#define NEWZNAB_H

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QObject>
#include <QString>
#include <QUrl>

class QNetworkAccessManager;
class QNetworkReply;

/*!
 * \brief Search on Usenet indexers with the Newznab API (the standard of Sonarr, Radarr, SABnzbd, NZBHydra...).
 *
 * The static functions build the addresses and read the answers (XML): no network, so they are easy to test.
 * NewznabClient below sends the requests.
 * The API key is a secret: it is never written in a message (cf maskKey()).
 */
class Newznab
{
public:
    struct Indexer {
        QString name;
        QString url;        //!< address of the indexer, with or without "/api" at the end
        QString apiKey;
        bool    enabled = true;

        Indexer() = default;
        Indexer(const QString &aName, const QString &aUrl, const QString &aKey, bool on = true) :
            name(aName), url(aUrl), apiKey(aKey), enabled(on) {}
        QString displayName() const; //!< the name, or the host of the address
        bool    isValid() const { return !url.trimmed().isEmpty() && !apiKey.trimmed().isEmpty(); }
        bool    isPlainHttp() const;  //!< http:// : the API key travels in clear text
    };

    struct Category {
        int     id = 0;      //!< 0: all the categories
        QString name;
        bool    isSub = false;

        Category() = default;
        Category(int anId, const QString &aName, bool sub = false) : id(anId), name(aName), isSub(sub) {}
    };

    struct Result {
        QString   indexer;   //!< name of the indexer
        QString   title;
        QString   guid;
        QString   nzbUrl;    //!< address of the NZB file
        QString   category;  //!< "Movies > HD" or the number of the category
        QString   group;
        QString   poster;
        qint64    size  = 0;
        QDateTime date;      //!< date of the post on Usenet (or of the indexer)
        int       files = -1;
        int       grabs = -1;
        QStringList alsoOn;  //!< the other indexers that have the same post (search on all the indexers)
    };

    //! what the user wants to see: sent to the indexer when it supports it, and checked again on the results
    struct Filters {
        qint64  minSize = 0;     //!< bytes, 0: no limit
        qint64  maxSize = 0;
        int     maxAgeDays = 0;
        QString group;           //!< a part of the name of the newsgroup
        int     minFiles = 0;

        bool isEmpty() const { return !minSize && !maxSize && !maxAgeDays && group.trimmed().isEmpty() && !minFiles; }
        int  count() const;      //!< number of filters used
        bool matches(const Result &r, const QDateTime &now = QDateTime::currentDateTimeUtc()) const;
    };

    //! requests and downloads of the day, when the indexer says it (newznab:apilimits)
    struct Limits {
        int apiCurrent = -1, apiMax = -1, grabCurrent = -1, grabMax = -1;
        bool isKnown() const { return apiMax > 0 || grabMax > 0; }
    };

    struct Page {
        QList<Result> results;
        int           offset = 0;
        int           total  = -1;   //!< -1: the indexer does not say it
        QString       error;         //!< not empty: the indexer refused (plain words)
        QString       indexer;       //!< name of the indexer that answered
        Limits        limits;
    };

    static QUrl apiUrl(const Indexer &indexer);                       //!< the address of the API, without parameters
    static QUrl capsUrl(const Indexer &indexer);
    static QUrl searchUrl(const Indexer &indexer, const QString &query, int category, int offset, int limit,
                          const Filters &filters);
    static QUrl searchUrl(const Indexer &indexer, const QString &query, int category, int offset, int limit = 100);
    static QUrl nzbUrl(const Indexer &indexer, const Result &result); //!< with the API key if the address of the indexer misses it

    static Page            parseSearch(const QByteArray &xml, const QString &indexerName);
    static QList<Category> parseCaps(const QByteArray &xml, QString *error = nullptr);
    static QList<Category> defaultCategories();                       //!< the standard categories, when the indexer does not give them
    static QString         parseError(const QByteArray &xml);         //!< "" or the error of the indexer in plain words
    static QString         errorText(int code, const QString &description);
    static bool            looksLikeNzb(const QByteArray &data);
    static QString         postKey(const Result &r);  //!< the title without case, dots and spaces: the same for the same post on several indexers
    static bool            isSamePost(const Result &a, const Result &b);  //!< same title (case, dots and spaces ignored) and about the same size
    //! adds the results to the list; a post already there is not added again, its indexer is added to alsoOn. Returns how many were added
    static int             mergeResults(QList<Result> &list, const QList<Result> &newOnes);

    static QString maskKey(const QString &text, const QString &apiKey); //!< the API key is replaced by "<api key>"
    static QString safeFileName(const QString &title);                  //!< a name that every system accepts (without ".nzb")
    static QString uniquePath(const QString &folder, const QString &fileName); //!< "name (2).nzb" when "name.nzb" exists
};

/*!
 * \brief Sends the requests to an indexer: categories (caps), search, download of the NZB.
 * One answer for each request, by a signal; a request without an answer is stopped after the timeout.
 */
class NewznabClient : public QObject
{
    Q_OBJECT

public:
    explicit NewznabClient(QObject *parent = nullptr);

    void setTimeout(int ms) { _timeoutMs = ms; }
    void setUserAgent(const QString &agent) { _userAgent = agent; }

    void caps(const Newznab::Indexer &indexer);
    void search(const Newznab::Indexer &indexer, const QString &query, int category, int offset = 0,
                const Newznab::Filters &filters = Newznab::Filters());
    //! tag: given back with nzbSaved (to know why the file was asked)
    void saveNzb(const Newznab::Indexer &indexer, const Newznab::Result &result, const QString &folder, const QString &tag = QString());
    void abortSearches();   //!< the searches still running are dropped (no answer is sent for them)

signals:
    void capsDone(const QString &indexer, const QList<Newznab::Category> &categories, const QString &error);
    void searchDone(const Newznab::Page &page);
    void nzbSaved(const QString &path, const QString &error, const QString &tag);

private:
    QNetworkReply *_get(const QUrl &url);
    QString        _networkError(QNetworkReply *reply, const QByteArray &body, const QString &apiKey) const;

    QNetworkAccessManager *_net;
    int                    _timeoutMs = 30000;
    QString                _userAgent = "ngPost";
};

#endif // NEWZNAB_H
