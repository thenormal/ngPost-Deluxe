#include "Newznab.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPair>
#include <QStringList>
#include <QRegularExpression>
#include <QTimer>
#include <QUrlQuery>
#include <QXmlStreamReader>

#define NZ_TR(text) QCoreApplication::translate("Newznab", text)

QString Newznab::Indexer::displayName() const
{
    if (!name.trimmed().isEmpty())
        return name.trimmed();
    const QUrl u = QUrl::fromUserInput(url.trimmed());
    return u.host().isEmpty() ? url.trimmed() : u.host();
}

bool Newznab::Indexer::isPlainHttp() const
{
    return url.trimmed().toLower().startsWith("http://");
}

QUrl Newznab::apiUrl(const Indexer &indexer)
{
    QString text = indexer.url.trimmed();
    if (!text.contains("://"))
        text = "https://" + text;
    QUrl u(text);
    u.setQuery(QString());
    u.setFragment(QString());
    QString path = u.path();
    while (path.endsWith('/'))
        path.chop(1);
    if (!path.endsWith("/api", Qt::CaseInsensitive))
        path += "/api";
    u.setPath(path);
    return u;
}

namespace
{
//! "key=value&..." with every value encoded (a "+" or a "&" typed in the search stays a "+" or a "&")
QString encodeQuery(const QList<QPair<QString, QString>> &items)
{
    QStringList parts;
    for (const auto &kv : items)
        parts << QString::fromLatin1(QUrl::toPercentEncoding(kv.first)) + "=" + QString::fromLatin1(QUrl::toPercentEncoding(kv.second));
    return parts.join('&');
}
} // namespace

QUrl Newznab::capsUrl(const Indexer &indexer)
{
    QUrl u = apiUrl(indexer);
    u.setQuery(encodeQuery({{"t", "caps"}, {"apikey", indexer.apiKey.trimmed()}}), QUrl::StrictMode);
    return u;
}

QUrl Newznab::searchUrl(const Indexer &indexer, const QString &query, int category, int offset, int limit, const Filters &filters)
{
    QUrl u = apiUrl(indexer);
    QList<QPair<QString, QString>> items;
    items << qMakePair(QString("t"), QString("search"));
    if (!query.trimmed().isEmpty())
        items << qMakePair(QString("q"), query.trimmed());
    if (category > 0)
        items << qMakePair(QString("cat"), QString::number(category));
    // the indexers that know them return less results; the others ignore them (the results are filtered again)
    if (filters.maxAgeDays > 0)
        items << qMakePair(QString("maxage"), QString::number(filters.maxAgeDays));
    if (filters.minSize > 0)
        items << qMakePair(QString("minsize"), QString::number(filters.minSize));
    if (filters.maxSize > 0)
        items << qMakePair(QString("maxsize"), QString::number(filters.maxSize));
    items << qMakePair(QString("extended"), QString("1"))
          << qMakePair(QString("offset"), QString::number(qMax(0, offset)))
          << qMakePair(QString("limit"), QString::number(limit))
          << qMakePair(QString("apikey"), indexer.apiKey.trimmed());
    u.setQuery(encodeQuery(items), QUrl::StrictMode);
    return u;
}

QUrl Newznab::searchUrl(const Indexer &indexer, const QString &query, int category, int offset, int limit)
{
    return searchUrl(indexer, query, category, offset, limit, Filters());
}

QUrl Newznab::nzbUrl(const Indexer &indexer, const Result &result)
{
    QUrl u(result.nzbUrl);
    if (u.isRelative())
        u = apiUrl(indexer).resolved(u);
    QUrlQuery q(u);
    // some indexers give an address without the key: it is added only for the address of the same indexer
    const QString full = u.toString();
    const bool hasKey = full.contains("apikey=", Qt::CaseInsensitive) || full.contains(QRegularExpression("[?&]r=[^&]+"));
    if (!hasKey && !indexer.apiKey.trimmed().isEmpty()
            && u.host().compare(apiUrl(indexer).host(), Qt::CaseInsensitive) == 0)
    {
        q.addQueryItem("apikey", indexer.apiKey.trimmed());
        u.setQuery(q);
    }
    return u;
}

namespace
{
QDateTime parseDate(const QString &text)
{
    const QString t = text.trimmed();
    if (t.isEmpty())
        return QDateTime();
    QDateTime d = QDateTime::fromString(t, Qt::RFC2822Date);
    if (!d.isValid())
        d = QDateTime::fromString(t, Qt::ISODate);
    if (!d.isValid())
    {   // "Sat, 05 Dec 2026 08:00:00 GMT": RFC2822Date of Qt 5 does not know the names of the zones
        QString s = t;
        s.replace(QRegularExpression("\\s+(GMT|UTC|UT|Z)$"), " +0000");
        d = QDateTime::fromString(s, Qt::RFC2822Date);
    }
    return d;
}

//! "newznab:attr" => "attr": some indexers forget to declare the prefix, so the names are read without the namespaces
QString localName(const QXmlStreamReader &xml)
{
    const QString n = xml.name().toString();
    const int i = n.indexOf(':');
    return i < 0 ? n : n.mid(i + 1);
}

//! the text of the element where the reader is, without its children
QString elementText(QXmlStreamReader &xml)
{
    return xml.readElementText(QXmlStreamReader::SkipChildElements).trimmed();
}
} // namespace

QString Newznab::errorText(int code, const QString &description)
{
    switch (code)
    {
    case 100: return NZ_TR("The API key is wrong. Copy it again from your account on the indexer.");
    case 101: return NZ_TR("Your account on the indexer is suspended.");
    case 102: return NZ_TR("Your account on the indexer is not allowed to use the API.");
    case 500: return NZ_TR("The limit of requests of the day is reached. Try again tomorrow, or use another indexer.");
    case 501: return NZ_TR("The limit of downloads of the day is reached. Try again tomorrow, or use another indexer.");
    case 202:
    case 203: return NZ_TR("The indexer does not support this search.");
    case 300: return NZ_TR("The indexer does not have this NZB any more.");
    case 910: return NZ_TR("The API of the indexer is turned off.");
    default:
        break;
    }
    const QString desc = description.trimmed();
    return desc.isEmpty() ? NZ_TR("The indexer answered with the error %1.").arg(code)
                          : NZ_TR("The indexer answered: %1 (error %2).").arg(desc).arg(code);
}

QString Newznab::parseError(const QByteArray &data)
{
    QXmlStreamReader xml(data);
    while (!xml.atEnd())
    {
        xml.readNext();
        if (xml.isStartElement())
        {
            if (xml.name() == QLatin1String("error"))
            {
                const QXmlStreamAttributes a = xml.attributes();
                return errorText(a.value("code").toString().toInt(), a.value("description").toString());
            }
            if (xml.name() == QLatin1String("rss") || xml.name() == QLatin1String("caps") || xml.name() == QLatin1String("nzb"))
                return QString(); // a normal answer
        }
    }
    return QString();
}

Newznab::Page Newznab::parseSearch(const QByteArray &data, const QString &indexerName)
{
    Page page;
    page.indexer = indexerName;
    page.error = parseError(data);
    if (!page.error.isEmpty())
        return page;

    QXmlStreamReader xml(data);
    xml.setNamespaceProcessing(false);
    bool rss = false;
    Result *item = nullptr;
    QList<Result> results;
    int catId = 0;
    while (!xml.atEnd())
    {
        xml.readNext();
        if (xml.isStartElement())
        {
            const QString name = localName(xml);
            if (name == QLatin1String("rss"))
                rss = true;
            else if (name == QLatin1String("apilimits") && !item)
            {
                const QXmlStreamAttributes a = xml.attributes();
                bool ok = false;
                int v = a.value("apicurrent").toString().toInt(&ok);   if (ok) page.limits.apiCurrent = v;
                v = a.value("apimax").toString().toInt(&ok);           if (ok) page.limits.apiMax = v;
                v = a.value("grabcurrent").toString().toInt(&ok);      if (ok) page.limits.grabCurrent = v;
                v = a.value("grabmax").toString().toInt(&ok);          if (ok) page.limits.grabMax = v;
            }
            else if (name == QLatin1String("response") && !item)
            {
                const QXmlStreamAttributes a = xml.attributes();
                page.offset = a.value("offset").toString().toInt();
                bool ok = false;
                const int total = a.value("total").toString().toInt(&ok);
                page.total = ok ? total : -1;
            }
            else if (name == QLatin1String("item"))
            {
                results.append(Result());
                item = &results.last();
                item->indexer = indexerName;
                catId = 0;
            }
            else if (item)
            {
                if (name == QLatin1String("title"))
                    item->title = elementText(xml);
                else if (name == QLatin1String("guid"))
                    item->guid = elementText(xml);
                else if (name == QLatin1String("link"))
                {
                    const QString link = elementText(xml);
                    if (item->nzbUrl.isEmpty())
                        item->nzbUrl = link;
                }
                else if (name == QLatin1String("pubDate"))
                {
                    if (!item->date.isValid())
                        item->date = parseDate(elementText(xml));
                }
                else if (name == QLatin1String("category"))
                {
                    const QString cat = elementText(xml);
                    if (!cat.isEmpty())
                        item->category = cat;
                }
                else if (name == QLatin1String("enclosure"))
                {
                    const QXmlStreamAttributes a = xml.attributes();
                    const QString url = a.value("url").toString().trimmed();
                    if (!url.isEmpty())
                        item->nzbUrl = url; // the enclosure is the NZB, the link is sometimes the page of the item
                    if (item->size <= 0)
                        item->size = a.value("length").toString().toLongLong();
                }
                else if (name == QLatin1String("attr"))
                {
                    const QXmlStreamAttributes a = xml.attributes();
                    const QString key = a.value("name").toString().toLower(), val = a.value("value").toString().trimmed();
                    if (key == "size")
                        item->size = val.toLongLong();
                    else if (key == "files")
                        item->files = val.toInt();
                    else if (key == "grabs")
                        item->grabs = val.toInt();
                    else if (key == "group")
                        item->group = val;
                    else if (key == "poster")
                        item->poster = val;
                    else if (key == "usenetdate")
                    {
                        const QDateTime d = parseDate(val);
                        if (d.isValid())
                            item->date = d;
                    }
                    else if (key == "category" && !catId)
                        catId = val.toInt();
                }
            }
        }
        else if (xml.isEndElement() && localName(xml) == QLatin1String("item") && item)
        {
            if (item->category.isEmpty() && catId)
                item->category = QString::number(catId);
            if (item->title.isEmpty() || item->nzbUrl.isEmpty())
                results.removeLast(); // nothing to download
            item = nullptr;
        }
    }
    if (xml.hasError() && results.isEmpty())
    {
        page.error = rss ? NZ_TR("The answer of the indexer is not complete. Try again.")
                         : NZ_TR("The answer is not the one of an indexer. Check the address (it is often https://name-of-the-indexer/api).");
        return page;
    }
    if (!rss)
    {
        page.error = NZ_TR("The answer is not the one of an indexer. Check the address (it is often https://name-of-the-indexer/api).");
        return page;
    }
    page.results = results;
    return page;
}

QList<Newznab::Category> Newznab::parseCaps(const QByteArray &data, QString *error)
{
    QList<Category> out;
    const QString err = parseError(data);
    if (!err.isEmpty())
    {
        if (error)
            *error = err;
        return out;
    }
    QXmlStreamReader xml(data);
    bool caps = false;
    while (!xml.atEnd())
    {
        xml.readNext();
        if (!xml.isStartElement())
            continue;
        if (xml.name() == QLatin1String("caps"))
            caps = true;
        else if (caps && (xml.name() == QLatin1String("category") || xml.name() == QLatin1String("subcat")))
        {
            const QXmlStreamAttributes a = xml.attributes();
            Category c;
            c.id = a.value("id").toString().toInt();
            c.name = a.value("name").toString().trimmed();
            c.isSub = xml.name() == QLatin1String("subcat");
            if (c.id > 0 && !c.name.isEmpty())
                out << c;
        }
    }
    if (!caps && error)
        *error = NZ_TR("The answer is not the one of an indexer. Check the address (it is often https://name-of-the-indexer/api).");
    return out;
}

QList<Newznab::Category> Newznab::defaultCategories()
{
    return QList<Category>{
        {2000, NZ_TR("Movies"), false},
        {5000, NZ_TR("TV"), false},
        {3000, NZ_TR("Audio"), false},
        {7000, NZ_TR("Books"), false},
        {1000, NZ_TR("Console"), false},
        {4000, NZ_TR("PC"), false},
        {6000, NZ_TR("XXX"), false},
        {8000, NZ_TR("Other"), false},
    };
}

int Newznab::Filters::count() const
{
    return (minSize > 0 ? 1 : 0) + (maxSize > 0 ? 1 : 0) + (maxAgeDays > 0 ? 1 : 0) + (group.trimmed().isEmpty() ? 0 : 1) + (minFiles > 0 ? 1 : 0);
}

bool Newznab::Filters::matches(const Result &r, const QDateTime &now) const
{
    // an information that the indexer does not give does not hide the post
    if (minSize > 0 && r.size > 0 && r.size < minSize)
        return false;
    if (maxSize > 0 && r.size > 0 && r.size > maxSize)
        return false;
    if (maxAgeDays > 0 && r.date.isValid() && r.date.secsTo(now) > static_cast<qint64>(maxAgeDays) * 86400)
        return false;
    if (minFiles > 0 && r.files >= 0 && r.files < minFiles)
        return false;
    const QString g = group.trimmed();
    if (!g.isEmpty() && !r.group.contains(g, Qt::CaseInsensitive))
        return false;
    return true;
}

namespace
{
QString simpleTitle(const QString &title)
{
    QString t = title.toLower();
    t.remove(QRegularExpression("[\\s._\\-]+"));
    return t;
}
} // namespace

QString Newznab::postKey(const Result &r)
{
    return simpleTitle(r.title);
}

bool Newznab::isSamePost(const Result &a, const Result &b)
{
    if (simpleTitle(a.title) != simpleTitle(b.title))
        return false;
    if (a.size <= 0 || b.size <= 0)
        return true;
    const qint64 diff = qAbs(a.size - b.size);
    return diff <= qMax(a.size, b.size) / 50; // 2 %: the indexers do not count the size the same way
}

int Newznab::mergeResults(QList<Result> &list, const QList<Result> &newOnes)
{
    int added = 0;
    for (const Result &r : newOnes)
    {
        bool found = false;
        for (Result &old : list)
            if (isSamePost(old, r))
            {
                found = true;
                if (old.indexer != r.indexer && !old.alsoOn.contains(r.indexer))
                    old.alsoOn << r.indexer;
                if (old.files < 0) old.files = r.files;
                if (old.group.isEmpty()) old.group = r.group;
                break;
            }
        if (!found)
        {
            list << r;
            ++added;
        }
    }
    return added;
}

bool Newznab::looksLikeNzb(const QByteArray &data)
{
    const QByteArray head = data.left(4096);
    return head.contains("<nzb") && data.contains("<segment");
}

QString Newznab::maskKey(const QString &text, const QString &apiKey)
{
    QString out = text;
    const QString key = apiKey.trimmed();
    if (key.size() >= 4)
        out.replace(key, "<api key>");
    // and any apikey=... of an address
    out.replace(QRegularExpression("(apikey=)[^&\\s\"'<]+", QRegularExpression::CaseInsensitiveOption), "\\1<api key>");
    return out;
}

QString Newznab::safeFileName(const QString &title)
{
    QString name = title.trimmed();
    name.replace(QRegularExpression("[<>:\"/\\\\|?*\\x00-\\x1F]"), "_");
    while (name.endsWith('.') || name.endsWith(' '))
        name.chop(1);
    if (name.size() > 180)
        name = name.left(180).trimmed();
    static const QStringList reserved = {"CON", "PRN", "AUX", "NUL", "COM1", "COM2", "COM3", "COM4", "LPT1", "LPT2", "LPT3"};
    if (name.isEmpty() || reserved.contains(name.toUpper()))
        name = "download" + (name.isEmpty() ? QString() : "_" + name);
    return name;
}

QString Newznab::uniquePath(const QString &folder, const QString &fileName)
{
    QDir dir(folder);
    QString path = dir.absoluteFilePath(fileName);
    if (!QFileInfo::exists(path))
        return path;
    const QFileInfo fi(fileName);
    const QString base = fi.completeBaseName(), ext = fi.suffix().isEmpty() ? QString() : "." + fi.suffix();
    for (int i = 2; ; ++i)
    {
        path = dir.absoluteFilePath(QString("%1 (%2)%3").arg(base).arg(i).arg(ext));
        if (!QFileInfo::exists(path))
            return path;
    }
}


NewznabClient::NewznabClient(QObject *parent) :
    QObject(parent), _net(new QNetworkAccessManager(this))
{}

QNetworkReply *NewznabClient::_get(const QUrl &url)
{
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::UserAgentHeader, _userAgent);
    req.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
    QNetworkReply *reply = _net->get(req);
    QTimer *timer = new QTimer(reply);
    timer->setSingleShot(true);
    connect(timer, &QTimer::timeout, reply, [reply](){
        reply->setProperty("timedOut", true);
        reply->abort();
    });
    timer->start(_timeoutMs);
    return reply;
}

QString NewznabClient::_networkError(QNetworkReply *reply, const QByteArray &body, const QString &apiKey) const
{
    const QString err = Newznab::parseError(body);
    if (!err.isEmpty())
        return err;
    if (reply->property("timedOut").toBool())
        return tr("The indexer did not answer in %1 seconds.").arg(_timeoutMs / 1000);
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status == 401 || status == 403)
        return tr("The indexer refused the request (HTTP %1): check the API key.").arg(status);
    if (status == 404)
        return tr("Nothing at this address (HTTP 404): check the address of the indexer (it is often https://name-of-the-indexer/api).");
    if (status == 429)
        return Newznab::errorText(500, QString());
    if (reply->error() != QNetworkReply::NoError)
        return Newznab::maskKey(tr("Connection error: %1").arg(reply->errorString()), apiKey);
    if (status >= 400)
        return tr("The indexer answered with the HTTP error %1.").arg(status);
    return QString();
}

void NewznabClient::caps(const Newznab::Indexer &indexer)
{
    const QString name = indexer.displayName(), key = indexer.apiKey;
    QNetworkReply *reply = _get(Newznab::capsUrl(indexer));
    connect(reply, &QNetworkReply::finished, this, [this, reply, name, key](){
        reply->deleteLater();
        const QByteArray body = reply->isOpen() ? reply->readAll() : QByteArray();
        QString error = _networkError(reply, body, key);
        QList<Newznab::Category> cats;
        if (error.isEmpty())
            cats = Newznab::parseCaps(body, &error);
        emit capsDone(name, cats, error);
    });
}

void NewznabClient::search(const Newznab::Indexer &indexer, const QString &query, int category, int offset, const Newznab::Filters &filters)
{
    const QString name = indexer.displayName(), key = indexer.apiKey;
    QNetworkReply *reply = _get(Newznab::searchUrl(indexer, query, category, offset, 100, filters));
    reply->setProperty("search", true);
    connect(reply, &QNetworkReply::finished, this, [this, reply, name, key, offset](){
        reply->deleteLater();
        if (reply->property("dropped").toBool())
            return;
        const QByteArray body = reply->isOpen() ? reply->readAll() : QByteArray();
        Newznab::Page page;
        page.error = _networkError(reply, body, key);
        if (page.error.isEmpty())
            page = Newznab::parseSearch(body, name);
        if (page.offset == 0)
            page.offset = offset;
        page.indexer = name;
        emit searchDone(page);
    });
}

void NewznabClient::saveNzb(const Newznab::Indexer &indexer, const Newznab::Result &result, const QString &folder, const QString &tag)
{
    const QString key = indexer.apiKey, title = result.title;
    QNetworkReply *reply = _get(Newznab::nzbUrl(indexer, result));
    connect(reply, &QNetworkReply::finished, this, [this, reply, key, title, folder, tag](){
        reply->deleteLater();
        const QByteArray body = reply->isOpen() ? reply->readAll() : QByteArray();
        QString error = _networkError(reply, body, key);
        if (error.isEmpty() && !Newznab::looksLikeNzb(body))
            error = tr("The indexer did not send an NZB file.");
        if (!error.isEmpty())
        {
            emit nzbSaved(QString(), error, tag);
            return;
        }
        if (!QDir().mkpath(folder))
        {
            emit nzbSaved(QString(), tr("The folder %1 cannot be created.").arg(QDir::toNativeSeparators(folder)), tag);
            return;
        }
        const QString path = Newznab::uniquePath(folder, Newznab::safeFileName(title) + ".nzb");
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(body) != body.size())
        {
            emit nzbSaved(QString(), tr("The file %1 cannot be written.").arg(QDir::toNativeSeparators(path)), tag);
            return;
        }
        file.close();
        emit nzbSaved(path, QString(), tag);
    });
}

void NewznabClient::abortSearches()
{
    for (QNetworkReply *reply : _net->findChildren<QNetworkReply *>())
        if (reply->property("search").toBool() && reply->isRunning())
        {
            reply->setProperty("dropped", true);
            reply->abort();
        }
}
