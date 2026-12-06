#ifndef DOWNLOADER_H
#define DOWNLOADER_H

#include <QByteArray>
#include <QCoreApplication>
#include <QList>
#include <QObject>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QUrl>

class QNetworkAccessManager;
class QNetworkReply;

/*!
 * \brief The download programs that receive an NZB file: SABnzbd (its API) and NZBGet (its JSON-RPC).
 *
 * ngPost sends the NZB file itself (not the address of the indexer): the API key of the indexer stays in ngPost,
 * and the download program does not need to reach the indexer.
 * The static functions build the requests and read the answers: no network, so they are easy to test.
 * DownloaderClient below sends the requests. The API key and the password are secrets: never written in a message.
 */
class Downloader
{
    Q_DECLARE_TR_FUNCTIONS(Downloader)

public:
    enum Type {SABNZBD = 0, NZBGET = 1};

    struct Program {
        QString name;
        Type    type = SABNZBD;
        QString url;        //!< address of the web interface (for example http://localhost:8080)
        QString apiKey;     //!< SABnzbd: API key (or NZB key)
        QString user;       //!< NZBGet: username (ControlUsername)
        QString password;   //!< NZBGet: password (ControlPassword)
        QString category;   //!< category given to the NZB (empty: the default one of the program)
        bool    enabled = true;

        QString displayName() const; //!< the name, or the type and the host
        bool    isValid() const;     //!< an address, and an API key for SABnzbd
        bool    isRemotePlainHttp() const; //!< http:// to another computer than this one or the local network
    };

    static QString typeName(Type type);         //!< "SABnzbd", "NZBGet"
    static QString typeKey(Type type);          //!< "sabnzbd", "nzbget" (configuration file)
    static Type    typeFromKey(const QString &key);
    static QString defaultUrl(Type type);       //!< http://localhost:8080, http://localhost:6789

    //! address of the API of SABnzbd, with the parameters given (the API key is added)
    static QUrl sabUrl(const Program &program, const QList<QPair<QString, QString>> &query);
    //! address of the JSON-RPC of NZBGet (the user and the password go in a header, not in the address)
    static QUrl nzbgetUrl(const Program &program);
    static QByteArray nzbgetAuthHeader(const Program &program); //!< "Basic ..." or empty

    static QByteArray nzbgetVersionRequest();
    //! request "append" of NZBGet: the file is sent in base64
    static QByteArray nzbgetAppendRequest(const QString &fileName, const QByteArray &nzb, const QString &category);
    static QString    nzbFileName(const QString &title); //!< title => "title.nzb", without the characters refused

    static QStringList parseSabCategories(const QByteArray &body, QString *error); //!< answer of mode=get_cats
    static bool        parseSabAdd(const QByteArray &body, QString *error);        //!< answer of mode=addfile
    static QString     parseNzbgetVersion(const QByteArray &body, QString *error);
    static bool        parseNzbgetAppend(const QByteArray &body, QString *error);

    static QString maskSecrets(const QString &text, const Program &program); //!< the API key and the password are hidden
};


/*!
 * \brief Sends the requests to the download programs: test of the connection and NZB file sent.
 */
class DownloaderClient : public QObject
{
    Q_OBJECT

public:
    explicit DownloaderClient(QObject *parent = nullptr);

    void setTimeout(int ms) { _timeoutMs = ms; }
    void setUserAgent(const QString &agent) { _userAgent = agent; }

    //! test of the connection: SABnzbd gives its categories, NZBGet its version
    void test(const Downloader::Program &program);
    //! sends the NZB file to the program; title: name of the job in its queue
    void send(const Downloader::Program &program, const QString &nzbPath, const QString &title, const QString &tag = QString());

signals:
    void tested(const QString &program, const QString &info, const QString &error);
    void sent(const QString &program, const QString &title, const QString &error, const QString &tag);

private:
    QNetworkReply *_post(const QUrl &url, const QByteArray &body, const QByteArray &contentType, const QByteArray &auth);
    QNetworkReply *_get(const QUrl &url);
    void _arm(QNetworkReply *reply);
    QString _networkError(QNetworkReply *reply, const Downloader::Program &program) const;

    QNetworkAccessManager *_net;
    int     _timeoutMs = 60000;
    QString _userAgent = "ngPost";
};

#endif // DOWNLOADER_H
