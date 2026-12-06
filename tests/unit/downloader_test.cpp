#include "Downloader.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrlQuery>
#include <iostream>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAILED line " << __LINE__ << ": " #cond "\n"; ++failures; } } while (0)

static const QByteArray sNzb = R"(<?xml version="1.0" encoding="UTF-8"?>
<nzb xmlns="http://www.newzbin.com/DTD/2003/nzb">
<file poster="a@b" date="1" subject="x"><groups><group>alt.binaries.test</group></groups>
<segments><segment bytes="100" number="1">abc@def</segment></segments></file>
</nzb>)";

//! a fake SABnzbd (key "sabkey", under /sabnzbd/api) and a fake NZBGet (user "nzbget", password "tegbzn", /jsonrpc)
class FakeDownloader : public QObject
{
public:
    QTcpServer server;
    QByteArray lastBody;
    QUrlQuery  lastQuery;
    QJsonArray lastParams;

    FakeDownloader()
    {
        server.listen(QHostAddress::LocalHost, 0);
        connect(&server, &QTcpServer::newConnection, this, [this](){
            while (QTcpSocket *s = server.nextPendingConnection())
            {
                connect(s, &QTcpSocket::readyRead, s, [this, s](){
                    QByteArray req = s->property("buf").toByteArray() + s->readAll();
                    s->setProperty("buf", req);
                    const int end = req.indexOf("\r\n\r\n");
                    if (end < 0)
                        return;
                    const QByteArray head = req.left(end);
                    int length = 0;
                    QByteArray auth;
                    for (const QByteArray &line : head.split('\n'))
                    {
                        const QByteArray l = line.trimmed();
                        if (l.toLower().startsWith("content-length:"))
                            length = l.mid(15).trimmed().toInt();
                        if (l.toLower().startsWith("authorization:"))
                            auth = l.mid(14).trimmed();
                    }
                    if (req.size() < end + 4 + length)
                        return; // the body is not complete yet
                    const QByteArray body = req.mid(end + 4, length);
                    const QUrl url(QString::fromLatin1("http://x") + QString::fromLatin1(head.split(' ').value(1)));
                    const QUrlQuery q(url);
                    int status = 200;
                    QByteArray answer;
                    if (url.path() == "/sabnzbd/api")
                    {
                        lastQuery = q;
                        lastBody  = body;
                        const QString mode = q.queryItemValue("mode");
                        if (q.queryItemValue("apikey") != "sabkey")
                            answer = R"({"status": false, "error": "API Key Incorrect"})";
                        else if (mode == "get_cats")
                            answer = R"({"categories": ["*", "movies", "tv"]})";
                        else if (mode == "addfile" && body.contains("<nzb") && body.contains("name=\"name\""))
                            answer = q.queryItemValue("nzbname") == "dupe" ? R"({"status": true, "nzo_ids": []})"
                                                                           : R"({"status": true, "nzo_ids": ["SABnzbd_nzo_1"]})";
                        else
                            answer = R"({"status": false, "error": "No file"})";
                    }
                    else if (url.path() == "/jsonrpc")
                    {
                        if (auth != "Basic " + QByteArray("nzbget:tegbzn").toBase64())
                        {
                            status = 401;
                            answer = "Unauthorized";
                        }
                        else
                        {
                            const QJsonObject o = QJsonDocument::fromJson(body).object();
                            lastParams = o.value("params").toArray();
                            if (o.value("method").toString() == "version")
                                answer = R"({"version": "1.1", "result": "21.1", "id": 1})";
                            else if (o.value("method").toString() == "append")
                                answer = QByteArray::fromBase64(lastParams.at(1).toString().toLatin1()).contains("<nzb")
                                        ? R"({"version": "1.1", "result": 42, "id": 2})"
                                        : R"({"version": "1.1", "result": 0, "id": 2})";
                            else
                                answer = R"({"version": "1.1", "error": {"name": "JsonRpcError", "code": 1, "message": "Method not found"}, "id": 3})";
                        }
                    }
                    else
                    {
                        status = 404;
                        answer = "not found";
                    }
                    s->write("HTTP/1.1 " + QByteArray::number(status) + (status == 200 ? " OK" : " Error")
                             + "\r\nContent-Type: application/json\r\nContent-Length: " + QByteArray::number(answer.size())
                             + "\r\nConnection: close\r\n\r\n" + answer);
                    s->disconnectFromHost();
                });
                connect(s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
            }
        });
    }
    QString address(const QString &path = QString()) const { return QString("http://127.0.0.1:%1%2").arg(server.serverPort()).arg(path); }
};

template <typename Fn>
static void waitFor(Fn done, int ms = 5000)
{
    QEventLoop loop;
    QTimer t;
    QObject::connect(&t, &QTimer::timeout, &loop, [&](){ if (done()) loop.quit(); });
    t.start(10);
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);

    // ---- addresses
    Downloader::Program sab;
    sab.url = "localhost:8080/sabnzbd/";
    sab.apiKey = "abc123";
    QUrl u = Downloader::sabUrl(sab, {{"mode", "addfile"}, {"nzbname", "A & B"}});
    CHECK(u.scheme() == "http" && u.host() == "localhost" && u.port() == 8080 && u.path() == "/sabnzbd/api");
    CHECK(QUrlQuery(u).queryItemValue("apikey") == "abc123");
    CHECK(QUrlQuery(u).queryItemValue("output") == "json");
    CHECK(QUrlQuery(u).queryItemValue("nzbname", QUrl::FullyDecoded) == "A & B");
    sab.url = "http://192.168.1.5:8080/api";
    CHECK(Downloader::sabUrl(sab, {}).path() == "/api");

    Downloader::Program nzbget;
    nzbget.type = Downloader::NZBGET;
    nzbget.url = "http://nas.lan:6789/jsonrpc/";
    nzbget.user = "nzbget";
    nzbget.password = "tegbzn";
    CHECK(Downloader::nzbgetUrl(nzbget).toString() == "http://nas.lan:6789/jsonrpc");
    CHECK(Downloader::nzbgetAuthHeader(nzbget) == "Basic " + QByteArray("nzbget:tegbzn").toBase64());

    // ---- validity, names, http warning
    Downloader::Program empty;
    CHECK(!empty.isValid());
    empty.url = "http://localhost:8080";
    CHECK(!empty.isValid());              // SABnzbd needs an API key
    empty.type = Downloader::NZBGET;
    CHECK(empty.isValid());               // NZBGet may have no password
    CHECK(empty.displayName() == "NZBGet (localhost)");
    CHECK(Downloader::typeFromKey("NZBGet") == Downloader::NZBGET && Downloader::typeFromKey("other") == Downloader::SABNZBD);
    Downloader::Program p;
    for (const char *local : {"http://localhost:8080", "http://127.0.0.1:8080", "http://192.168.1.20:8080",
                              "http://10.0.0.2:6789", "http://nas.local:8080", "http://nas:8080", "https://my.server.com"})
    {
        p.url = local;
        CHECK(!p.isRemotePlainHttp());
    }
    p.url = "http://my.server.com:8080";
    CHECK(p.isRemotePlainHttp());
    p.url = "http://8.8.8.8:8080";
    CHECK(p.isRemotePlainHttp());

    // ---- file names, secrets
    CHECK(Downloader::nzbFileName("A/B: C?") == "A_B_ C_.nzb");
    CHECK(Downloader::nzbFileName("  ") == "ngPost.nzb");
    Downloader::Program secret;
    secret.apiKey = "verysecret";
    secret.password = "pass123";
    const QString masked = Downloader::maskSecrets("x verysecret y pass123 http://h/api?apikey=other&mode=1", secret);
    CHECK(!masked.contains("verysecret") && !masked.contains("pass123") && !masked.contains("other"));

    // ---- answers read
    QString err;
    CHECK(Downloader::parseSabCategories(R"({"categories": ["*", "movies"]})", &err) == QStringList{"movies"} && err.isEmpty());
    Downloader::parseSabCategories(R"({"status": false, "error": "API Key Incorrect"})", &err);
    CHECK(err.contains("API key"));
    err.clear();
    CHECK(Downloader::parseSabAdd(R"({"status": true, "nzo_ids": ["x"]})", &err) && err.isEmpty());
    CHECK(!Downloader::parseSabAdd(R"({"status": true, "nzo_ids": []})", &err) && err.contains("duplicate"));
    CHECK(!Downloader::parseSabAdd("API Key Incorrect", &err) && err.contains("API key"));
    err.clear();
    CHECK(Downloader::parseNzbgetVersion(R"({"result": "21.1"})", &err) == "21.1" && err.isEmpty());
    CHECK(Downloader::parseNzbgetVersion("<html>", &err).isEmpty() && !err.isEmpty());
    err.clear();
    CHECK(Downloader::parseNzbgetAppend(R"({"result": 7})", &err) && err.isEmpty());
    CHECK(!Downloader::parseNzbgetAppend(R"({"result": 0})", &err) && !err.isEmpty());
    CHECK(!Downloader::parseNzbgetAppend(R"({"error": {"message": "Bad"}})", &err) && err.contains("Bad"));
    const QJsonArray params = QJsonDocument::fromJson(Downloader::nzbgetAppendRequest("a.nzb", "DATA", " tv ")).object().value("params").toArray();
    CHECK(params.size() == 10 && params.at(0).toString() == "a.nzb" && params.at(1).toString() == QString::fromLatin1(QByteArray("DATA").toBase64())
          && params.at(2).toString() == "tv");

    // ---- with the fake programs
    QTemporaryDir dir;
    const QString nzbPath = dir.filePath("post.nzb");
    {
        QFile f(nzbPath);
        f.open(QIODevice::WriteOnly);
        f.write(sNzb);
    }
    FakeDownloader fake;
    DownloaderClient client;
    client.setTimeout(3000);
    QString gotName, gotInfo, gotError, gotTag;
    bool done = false;
    QObject::connect(&client, &DownloaderClient::tested, [&](const QString &name, const QString &info, const QString &error){
        gotName = name; gotInfo = info; gotError = error; done = true;
    });
    QObject::connect(&client, &DownloaderClient::sent, [&](const QString &name, const QString &, const QString &error, const QString &tag){
        gotName = name; gotError = error; gotTag = tag; done = true;
    });

    Downloader::Program fsab;
    fsab.name = "My SAB";
    fsab.url = fake.address("/sabnzbd");
    fsab.apiKey = "sabkey";
    fsab.category = "movies";

    done = false;
    client.test(fsab);
    waitFor([&](){ return done; });
    CHECK(done && gotError.isEmpty() && gotInfo.contains("movies") && gotInfo.contains("tv") && gotName == "My SAB");

    done = false;
    client.send(fsab, nzbPath, "Big.Buck.Bunny", "t1");
    waitFor([&](){ return done; });
    CHECK(done && gotError.isEmpty() && gotTag == "t1");
    CHECK(fake.lastQuery.queryItemValue("mode") == "addfile" && fake.lastQuery.queryItemValue("cat") == "movies"
          && fake.lastQuery.queryItemValue("nzbname") == "Big.Buck.Bunny");
    CHECK(fake.lastBody.contains("filename=\"Big.Buck.Bunny.nzb\"") && fake.lastBody.contains("abc@def"));

    done = false;
    client.send(fsab, nzbPath, "dupe");
    waitFor([&](){ return done; });
    CHECK(done && gotError.contains("duplicate"));

    Downloader::Program badSab = fsab;
    badSab.apiKey = "wrongkey";
    done = false;
    client.test(badSab);
    waitFor([&](){ return done; });
    CHECK(done && gotError.contains("API key") && !gotError.contains("wrongkey"));

    done = false;
    client.send(fsab, dir.filePath("missing.nzb"), "x");
    waitFor([&](){ return done; });
    CHECK(done && gotError.contains("cannot be read"));

    Downloader::Program fnzbget;
    fnzbget.type = Downloader::NZBGET;
    fnzbget.url = fake.address();
    fnzbget.user = "nzbget";
    fnzbget.password = "tegbzn";
    fnzbget.category = "Movies";

    done = false;
    client.test(fnzbget);
    waitFor([&](){ return done; });
    CHECK(done && gotError.isEmpty() && gotInfo == "NZBGet 21.1");

    done = false;
    client.send(fnzbget, nzbPath, "Big.Buck.Bunny");
    waitFor([&](){ return done; });
    CHECK(done && gotError.isEmpty());
    CHECK(fake.lastParams.at(0).toString() == "Big.Buck.Bunny.nzb" && fake.lastParams.at(2).toString() == "Movies");

    Downloader::Program badNzbget = fnzbget;
    badNzbget.password = "nope";
    done = false;
    client.test(badNzbget);
    waitFor([&](){ return done; });
    CHECK(done && gotError.contains("password") && gotError.contains("401"));

    Downloader::Program wrongPath = fsab;
    wrongPath.url = fake.address("/other");
    done = false;
    client.test(wrongPath);
    waitFor([&](){ return done; });
    CHECK(done && gotError.contains("404"));

    // nobody at the address
    Downloader::Program off = fsab;
    QTcpServer closed;
    closed.listen(QHostAddress::LocalHost, 0);
    off.url = QString("http://127.0.0.1:%1").arg(closed.serverPort());
    closed.close();
    done = false;
    client.test(off);
    waitFor([&](){ return done; });
    CHECK(done && gotError.contains("cannot be reached") && !gotError.contains("sabkey"));

    if (failures)
    {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "downloader_test: all the checks passed\n";
    return 0;
}
