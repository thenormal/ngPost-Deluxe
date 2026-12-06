#include "Downloader.h"

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QTimer>
#include <QUrlQuery>

QString Downloader::typeName(Type type)
{
    return type == NZBGET ? QStringLiteral("NZBGet") : QStringLiteral("SABnzbd");
}

QString Downloader::typeKey(Type type)
{
    return type == NZBGET ? QStringLiteral("nzbget") : QStringLiteral("sabnzbd");
}

Downloader::Type Downloader::typeFromKey(const QString &key)
{
    return key.trimmed().toLower() == "nzbget" ? NZBGET : SABNZBD;
}

QString Downloader::defaultUrl(Type type)
{
    return type == NZBGET ? QStringLiteral("http://localhost:6789") : QStringLiteral("http://localhost:8080");
}

QString Downloader::Program::displayName() const
{
    if (!name.trimmed().isEmpty())
        return name.trimmed();
    const QUrl u = QUrl::fromUserInput(url.trimmed());
    return u.host().isEmpty() ? typeName(type) : QString("%1 (%2)").arg(typeName(type), u.host());
}

bool Downloader::Program::isValid() const
{
    if (url.trimmed().isEmpty())
        return false;
    return type == NZBGET || !apiKey.trimmed().isEmpty();
}

bool Downloader::Program::isRemotePlainHttp() const
{
    QString text = url.trimmed();
    if (!text.toLower().startsWith("http://"))
        return false;
    const QString host = QUrl(text).host().toLower();
    if (host.isEmpty() || host == "localhost" || host.endsWith(".local") || host.endsWith(".lan") || !host.contains('.'))
        return false;
    QHostAddress addr;
    if (addr.setAddress(host))
    {
        if (addr.isLoopback())
            return false;
        for (const char *net : {"10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16", "169.254.0.0/16", "100.64.0.0/10"})
            if (addr.isInSubnet(QHostAddress::parseSubnet(QString::fromLatin1(net))))
                return false;
    }
    return true;
}

//! the address typed, with http:// if missing, without the query and without the last "/api" or "/jsonrpc"
static QUrl baseUrl(const QString &typed, const QString &lastPart)
{
    QString text = typed.trimmed();
    if (!text.contains("://"))
        text = "http://" + text;
    QUrl u(text);
    u.setQuery(QString());
    u.setFragment(QString());
    QString path = u.path();
    while (path.endsWith('/'))
        path.chop(1);
    if (path.endsWith("/" + lastPart, Qt::CaseInsensitive))
        path.chop(lastPart.size() + 1);
    u.setPath(path + "/" + lastPart);
    return u;
}

QUrl Downloader::sabUrl(const Program &program, const QList<QPair<QString, QString>> &query)
{
    QUrl u = baseUrl(program.url, "api");
    QUrlQuery q;
    for (const auto &kv : query)
        q.addQueryItem(kv.first, QString::fromLatin1(QUrl::toPercentEncoding(kv.second)));
    q.addQueryItem("output", "json");
    q.addQueryItem("apikey", QString::fromLatin1(QUrl::toPercentEncoding(program.apiKey.trimmed())));
    u.setQuery(q);
    return u;
}

QUrl Downloader::nzbgetUrl(const Program &program)
{
    QUrl u = baseUrl(program.url, "jsonrpc");
    u.setUserName(QString());
    u.setPassword(QString());
    return u;
}

QByteArray Downloader::nzbgetAuthHeader(const Program &program)
{
    if (program.user.isEmpty() && program.password.isEmpty())
        return QByteArray();
    return "Basic " + QString("%1:%2").arg(program.user, program.password).toUtf8().toBase64();
}

QByteArray Downloader::nzbgetVersionRequest()
{
    QJsonObject o;
    o.insert("method", "version");
    o.insert("params", QJsonArray());
    o.insert("id", 1);
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}

QByteArray Downloader::nzbgetAppendRequest(const QString &fileName, const QByteArray &nzb, const QString &category)
{
    // append(NZBFilename, NZBContent, Category, Priority, AddToTop, AddPaused, DupeKey, DupeScore, DupeMode, PPParameters)
    QJsonArray params;
    params << fileName << QString::fromLatin1(nzb.toBase64()) << category.trimmed() << 0 << false << false
           << QString() << 0 << QStringLiteral("SCORE") << QJsonArray();
    QJsonObject o;
    o.insert("method", "append");
    o.insert("params", params);
    o.insert("id", 2);
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}

QString Downloader::nzbFileName(const QString &title)
{
    QString name = title;
    name.replace(QRegularExpression(R"([\\/:*?"<>|\x00-\x1f])"), "_");
    name = name.trimmed();
    if (name.isEmpty())
        name = "ngPost";
    if (name.size() > 200)
        name = name.left(200);
    return name + ".nzb";
}

//! message of an answer of SABnzbd that says it failed ({"status": false, "error": "..."}, or the old plain text)
static QString sabError(const QByteArray &body, const QJsonObject &o)
{
    QString err = o.value("error").toString();
    if (err.isEmpty() && o.isEmpty())
        err = QString::fromUtf8(body).trimmed().left(200);
    if (err.contains("API Key", Qt::CaseInsensitive))
        return Downloader::tr("SABnzbd refused the API key (%1): copy it from Config > General > Security of SABnzbd.").arg(err);
    return err.isEmpty() ? Downloader::tr("SABnzbd did not accept the request.") : Downloader::tr("SABnzbd answered: %1").arg(err);
}

QStringList Downloader::parseSabCategories(const QByteArray &body, QString *error)
{
    const QJsonObject o = QJsonDocument::fromJson(body).object();
    if (!o.contains("categories"))
    {
        if (error)
            *error = sabError(body, o);
        return QStringList();
    }
    QStringList cats;
    for (const QJsonValue &v : o.value("categories").toArray())
        if (v.toString() != "*" && !v.toString().isEmpty())
            cats << v.toString();
    return cats;
}

bool Downloader::parseSabAdd(const QByteArray &body, QString *error)
{
    const QJsonObject o = QJsonDocument::fromJson(body).object();
    if (o.value("status").toBool() && !o.value("nzo_ids").toArray().isEmpty())
        return true;
    if (error)
        *error = o.value("status").toBool() ? tr("SABnzbd did not add the NZB to its queue (it may be a duplicate).")
                                            : sabError(body, o);
    return false;
}

//! message of an answer of NZBGet with an error ({"error": {"message": "..."}})
static QString nzbgetError(const QJsonObject &o)
{
    const QJsonValue e = o.value("error");
    if (e.isObject())
        return Downloader::tr("NZBGet answered: %1").arg(e.toObject().value("message").toString());
    if (e.isString() && !e.toString().isEmpty())
        return Downloader::tr("NZBGet answered: %1").arg(e.toString());
    return QString();
}

QString Downloader::parseNzbgetVersion(const QByteArray &body, QString *error)
{
    const QJsonObject o = QJsonDocument::fromJson(body).object();
    const QString err = nzbgetError(o);
    if (!err.isEmpty() || !o.value("result").isString())
    {
        if (error)
            *error = err.isEmpty() ? tr("The answer is not the one of NZBGet: check the address.") : err;
        return QString();
    }
    return o.value("result").toString();
}

bool Downloader::parseNzbgetAppend(const QByteArray &body, QString *error)
{
    const QJsonObject o = QJsonDocument::fromJson(body).object();
    const QString err = nzbgetError(o);
    if (err.isEmpty() && o.value("result").toInt() > 0)
        return true;
    if (error)
        *error = err.isEmpty() ? tr("NZBGet did not add the NZB to its queue.") : err;
    return false;
}

QString Downloader::maskSecrets(const QString &text, const Program &program)
{
    QString out = text;
    for (const QString &secret : {program.apiKey.trimmed(), program.password})
        if (secret.size() >= 3)
            out.replace(secret, "<secret>");
    out.replace(QRegularExpression("apikey=[^&\\s]+", QRegularExpression::CaseInsensitiveOption), "apikey=<secret>");
    return out;
}


DownloaderClient::DownloaderClient(QObject *parent) :
    QObject(parent), _net(new QNetworkAccessManager(this))
{}

void DownloaderClient::_arm(QNetworkReply *reply)
{
    QTimer *timer = new QTimer(reply);
    timer->setSingleShot(true);
    connect(timer, &QTimer::timeout, reply, [reply](){
        reply->setProperty("timedOut", true);
        reply->abort();
    });
    timer->start(_timeoutMs);
}

QNetworkReply *DownloaderClient::_get(const QUrl &url)
{
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::UserAgentHeader, _userAgent);
    req.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
    QNetworkReply *reply = _net->get(req);
    _arm(reply);
    return reply;
}

QNetworkReply *DownloaderClient::_post(const QUrl &url, const QByteArray &body, const QByteArray &contentType, const QByteArray &auth)
{
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::UserAgentHeader, _userAgent);
    req.setHeader(QNetworkRequest::ContentTypeHeader, contentType);
    if (!auth.isEmpty())
        req.setRawHeader("Authorization", auth);
    QNetworkReply *reply = _net->post(req, body);
    _arm(reply);
    return reply;
}

QString DownloaderClient::_networkError(QNetworkReply *reply, const Downloader::Program &program) const
{
    const QString who = Downloader::typeName(program.type);
    if (reply->property("timedOut").toBool())
        return tr("%1 did not answer in %2 seconds.").arg(who).arg(_timeoutMs / 1000);
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status == 401 || status == 403)
        return program.type == Downloader::NZBGET
                ? tr("NZBGet refused the username or the password (HTTP %1): they are in Settings > Security of NZBGet.").arg(status)
                : tr("SABnzbd refused the request (HTTP %1): check the API key.").arg(status);
    if (status == 404)
        return tr("Nothing at this address (HTTP 404): check the address of %1 (the one you open in the browser).").arg(who);
    if (reply->error() != QNetworkReply::NoError && status == 0)
        return Downloader::maskSecrets(tr("%1 cannot be reached: %2. Is it running, and is the address right?")
                                       .arg(who, reply->errorString()), program);
    if (status >= 400)
        return tr("%1 answered with the HTTP error %2.").arg(who).arg(status);
    return QString();
}

void DownloaderClient::test(const Downloader::Program &program)
{
    const QString name = program.displayName();
    QNetworkReply *reply = program.type == Downloader::NZBGET
            ? _post(Downloader::nzbgetUrl(program), Downloader::nzbgetVersionRequest(), "application/json", Downloader::nzbgetAuthHeader(program))
            : _get(Downloader::sabUrl(program, {{"mode", "get_cats"}}));
    connect(reply, &QNetworkReply::finished, this, [this, reply, program, name](){
        reply->deleteLater();
        const QByteArray body = reply->isOpen() ? reply->readAll() : QByteArray();
        QString error = _networkError(reply, program), info;
        if (error.isEmpty())
        {
            if (program.type == Downloader::NZBGET)
            {
                const QString version = Downloader::parseNzbgetVersion(body, &error);
                if (error.isEmpty())
                    info = tr("NZBGet %1").arg(version);
            }
            else
            {
                const QStringList cats = Downloader::parseSabCategories(body, &error);
                if (error.isEmpty())
                    info = cats.isEmpty() ? tr("no category") : tr("categories: %1").arg(cats.join(", "));
            }
        }
        emit tested(name, info, error);
    });
}

void DownloaderClient::send(const Downloader::Program &program, const QString &nzbPath, const QString &title, const QString &tag)
{
    const QString name = program.displayName();
    QFile file(nzbPath);
    if (!file.open(QIODevice::ReadOnly))
    {
        // the signal is sent later, like the answers of the network
        QTimer::singleShot(0, this, [this, name, title, tag, nzbPath](){
            emit sent(name, title, tr("The file %1 cannot be read.").arg(nzbPath), tag);
        });
        return;
    }
    const QByteArray nzb = file.readAll();
    file.close();
    const QString fileName = Downloader::nzbFileName(title.isEmpty() ? QFileInfo(nzbPath).completeBaseName() : title);

    QNetworkReply *reply = nullptr;
    if (program.type == Downloader::NZBGET)
        reply = _post(Downloader::nzbgetUrl(program), Downloader::nzbgetAppendRequest(fileName, nzb, program.category),
                      "application/json", Downloader::nzbgetAuthHeader(program));
    else
    {
        QList<QPair<QString, QString>> query {{"mode", "addfile"}, {"nzbname", title}};
        if (!program.category.trimmed().isEmpty())
            query << qMakePair(QStringLiteral("cat"), program.category.trimmed());
        const QByteArray boundary = "ngPostBoundary" + QByteArray::number(qHash(fileName), 16);
        QByteArray body;
        body += "--" + boundary + "\r\n";
        body += "Content-Disposition: form-data; name=\"name\"; filename=\"" + fileName.toUtf8().replace('"', '_') + "\"\r\n";
        body += "Content-Type: application/x-nzb\r\n\r\n";
        body += nzb;
        body += "\r\n--" + boundary + "--\r\n";
        reply = _post(Downloader::sabUrl(program, query), body, "multipart/form-data; boundary=" + boundary, QByteArray());
    }
    connect(reply, &QNetworkReply::finished, this, [this, reply, program, name, title, tag](){
        reply->deleteLater();
        const QByteArray body = reply->isOpen() ? reply->readAll() : QByteArray();
        QString error = _networkError(reply, program);
        if (error.isEmpty())
        {
            if (program.type == Downloader::NZBGET)
                Downloader::parseNzbgetAppend(body, &error);
            else
                Downloader::parseSabAdd(body, &error);
        }
        emit sent(name, title, Downloader::maskSecrets(error, program), tag);
    });
}
