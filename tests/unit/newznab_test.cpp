#include "Newznab.h"

#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrlQuery>
#include <iostream>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAILED line " << __LINE__ << ": " #cond "\n"; ++failures; } } while (0)

static const QByteArray sSearch = R"(<?xml version="1.0" encoding="UTF-8"?>
<rss version="2.0" xmlns:atom="http://www.w3.org/2005/Atom" xmlns:newznab="http://www.newznab.com/DTD/2010/feeds/attributes/">
<channel>
<title>Test indexer</title>
<newznab:response offset="0" total="2"/>
<item>
  <title>Big.Buck.Bunny.2008.1080p</title>
  <guid isPermaLink="true">https://idx.test/details/abc</guid>
  <link>https://idx.test/getnzb/abc.nzb&amp;i=1&amp;r=KEY</link>
  <pubDate>Sat, 05 Dec 2026 08:00:00 +0000</pubDate>
  <category>Movies &gt; HD</category>
  <enclosure url="https://idx.test/getnzb/abc.nzb&amp;i=1&amp;r=KEY" length="1234567890" type="application/x-nzb"/>
  <newznab:attr name="category" value="2000"/>
  <newznab:attr name="category" value="2040"/>
  <newznab:attr name="size" value="1234567890"/>
  <newznab:attr name="files" value="57"/>
  <newznab:attr name="grabs" value="12"/>
  <newznab:attr name="group" value="alt.binaries.movies"/>
  <newznab:attr name="usenetdate" value="Fri, 04 Dec 2026 20:30:00 +0000"/>
</item>
<item>
  <title>Second item</title>
  <guid>def</guid>
  <link>https://idx.test/api?t=get&amp;id=def</link>
  <pubDate>Thu, 03 Dec 2026 10:00:00 GMT</pubDate>
  <newznab:attr name="category" value="5000"/>
  <newznab:attr name="size" value="2048"/>
</item>
<item>
  <title>No link: ignored</title>
</item>
</channel>
</rss>)";

static const QByteArray sCaps = R"(<?xml version="1.0" encoding="UTF-8"?>
<caps>
  <server version="1.0" title="Test"/>
  <limits max="100" default="50"/>
  <categories>
    <category id="2000" name="Movies">
      <subcat id="2040" name="HD"/>
      <subcat id="2045" name="UHD"/>
    </category>
    <category id="5000" name="TV"/>
  </categories>
</caps>)";

static const QByteArray sNzb = R"(<?xml version="1.0" encoding="UTF-8"?>
<nzb xmlns="http://www.newzbin.com/DTD/2003/nzb">
<file poster="a@b" date="1" subject="x"><groups><group>alt.binaries.test</group></groups>
<segments><segment bytes="100" number="1">abc@def</segment></segments></file>
</nzb>)";

static QByteArray errorXml(int code, const char *desc)
{
    return QString("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<error code=\"%1\" description=\"%2\"/>").arg(code).arg(desc).toUtf8();
}

//! a fake indexer: answers like Newznab, with the key "goodkey"
class FakeIndexer : public QObject
{
public:
    QTcpServer server;
    QString    lastQuery;

    FakeIndexer()
    {
        server.listen(QHostAddress::LocalHost, 0);
        connect(&server, &QTcpServer::newConnection, this, [this](){
            while (QTcpSocket *s = server.nextPendingConnection())
            {
                connect(s, &QTcpSocket::readyRead, s, [this, s](){
                    QByteArray req = s->property("buf").toByteArray() + s->readAll();
                    s->setProperty("buf", req);
                    if (!req.contains("\r\n\r\n"))
                        return;
                    const QByteArray target = req.split(' ').value(1);
                    QUrl url(QString::fromLatin1("http://x") + QString::fromLatin1(target));
                    lastQuery = url.query(QUrl::FullyEncoded);
                    QUrlQuery q(url);
                    int status = 200;
                    QByteArray body;
                    const QString t = q.queryItemValue("t"), key = q.queryItemValue("apikey");
                    if (url.path() == "/getnzb/abc.nzb")
                        body = sNzb;
                    else if (url.path() == "/notfound/api")
                    {
                        status = 404;
                        body = "nothing";
                    }
                    else if (url.path() != "/api")
                    {
                        body = "<html><body>a web page</body></html>";
                    }
                    else if (key != "goodkey")
                        body = errorXml(100, "Incorrect user credentials");
                    else if (t == "caps")
                        body = sCaps;
                    else if (t == "search" && q.queryItemValue("q") == "slow")
                        return; // no answer: the timeout must stop it
                    else if (t == "search" && q.queryItemValue("q") == "limit")
                        body = errorXml(500, "Request limit reached");
                    else if (t == "search")
                        body = sSearch;
                    else if (t == "get")
                        body = errorXml(300, "No such item");
                    else
                        body = errorXml(202, "No such function");
                    QByteArray resp = "HTTP/1.1 " + QByteArray::number(status) + (status == 200 ? " OK" : " Error")
                                      + "\r\nContent-Type: text/xml\r\nContent-Length: " + QByteArray::number(body.size())
                                      + "\r\nConnection: close\r\n\r\n" + body;
                    s->write(resp);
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

    // ---- addresses ----
    Newznab::Indexer idx{"Test", "https://idx.test", "abc123", true};
    CHECK(Newznab::apiUrl(idx).toString() == "https://idx.test/api");
    idx.url = "https://idx.test/api/";
    CHECK(Newznab::apiUrl(idx).toString() == "https://idx.test/api");
    idx.url = "idx.test/newznab";
    CHECK(Newznab::apiUrl(idx).toString() == "https://idx.test/newznab/api");
    idx.url = "https://idx.test/api?t=caps";
    CHECK(Newznab::apiUrl(idx).toString() == "https://idx.test/api");
    idx.url = "https://idx.test";
    const QString s = Newznab::searchUrl(idx, "a+b & c", 2040, 100).toString(QUrl::FullyEncoded);
    CHECK(s.contains("q=a%2Bb%20%26%20c"));
    CHECK(s.contains("cat=2040"));
    CHECK(s.contains("offset=100"));
    CHECK(s.contains("apikey=abc123"));
    CHECK(!Newznab::searchUrl(idx, "x", 0, 0).toString().contains("cat="));
    CHECK(Newznab::capsUrl(idx).toString() == "https://idx.test/api?t=caps&apikey=abc123");
    CHECK(!idx.isPlainHttp());
    CHECK(Newznab::Indexer({"", "http://idx.test", "k", true}).isPlainHttp());
    CHECK(Newznab::Indexer({"", "https://idx.test/api", "k", true}).displayName() == "idx.test");
    CHECK(Newznab::Indexer({"  ", "", "", true}).isValid() == false);

    // the address of the NZB: the key is added only when the address of the indexer misses it
    Newznab::Result r;
    r.nzbUrl = "https://idx.test/api?t=get&id=def";
    CHECK(Newznab::nzbUrl(idx, r).toString().contains("apikey=abc123"));
    r.nzbUrl = "https://idx.test/getnzb/abc.nzb&i=1&r=KEY";
    CHECK(!Newznab::nzbUrl(idx, r).toString().contains("apikey"));
    r.nzbUrl = "https://other.test/api?t=get&id=def";
    CHECK(!Newznab::nzbUrl(idx, r).toString().contains("apikey")); // never sent to another site

    // ---- answers ----
    Newznab::Page page = Newznab::parseSearch(sSearch, "Test");
    CHECK(page.error.isEmpty());
    CHECK(page.total == 2);
    CHECK(page.results.size() == 2);
    if (page.results.size() == 2)
    {
        const Newznab::Result &a = page.results.at(0);
        CHECK(a.title == "Big.Buck.Bunny.2008.1080p");
        CHECK(a.size == 1234567890LL);
        CHECK(a.files == 57);
        CHECK(a.grabs == 12);
        CHECK(a.group == "alt.binaries.movies");
        CHECK(a.category == "Movies > HD");
        CHECK(a.nzbUrl == "https://idx.test/getnzb/abc.nzb&i=1&r=KEY");
        CHECK(a.date == QDateTime(QDate(2026, 12, 4), QTime(20, 30), Qt::UTC));
        CHECK(a.indexer == "Test");
        const Newznab::Result &b = page.results.at(1);
        CHECK(b.category == "5000");
        CHECK(b.size == 2048);
        CHECK(b.files == -1);
        CHECK(b.date == QDateTime(QDate(2026, 12, 3), QTime(10, 0), Qt::UTC));
        CHECK(b.nzbUrl == "https://idx.test/api?t=get&id=def");
    }
    page = Newznab::parseSearch(errorXml(100, "Incorrect user credentials"), "Test");
    CHECK(page.error.contains("API key"));
    CHECK(page.results.isEmpty());
    CHECK(Newznab::parseError(errorXml(500, "x")).contains("limit"));
    CHECK(Newznab::parseError(errorXml(777, "Strange thing")).contains("Strange thing"));
    CHECK(Newznab::parseError(sSearch).isEmpty());
    page = Newznab::parseSearch("<html><body>login</body></html>", "Test");
    CHECK(!page.error.isEmpty());
    page = Newznab::parseSearch("<?xml version=\"1.0\"?><rss><channel><newznab:response offset=\"0\" total=\"0\"/></channel></rss>", "T");
    CHECK(page.error.isEmpty() && page.results.isEmpty());

    QString err;
    QList<Newznab::Category> cats = Newznab::parseCaps(sCaps, &err);
    CHECK(err.isEmpty());
    CHECK(cats.size() == 4);
    if (cats.size() == 4)
    {
        CHECK(cats.at(0).id == 2000 && cats.at(0).name == "Movies" && !cats.at(0).isSub);
        CHECK(cats.at(1).id == 2040 && cats.at(1).isSub);
        CHECK(cats.at(3).id == 5000);
    }
    err.clear();
    cats = Newznab::parseCaps(errorXml(100, "bad"), &err);
    CHECK(cats.isEmpty() && err.contains("API key"));
    CHECK(Newznab::defaultCategories().size() >= 6);

    // ---- names and secrets ----
    CHECK(Newznab::maskKey("https://x/api?t=search&apikey=abc123&q=1", "abc123") == "https://x/api?t=search&apikey=<api key>&q=1");
    CHECK(Newznab::maskKey("the key abc123 is wrong", "abc123") == "the key <api key> is wrong");
    CHECK(Newznab::maskKey("x?APIKEY=zzz", "") == "x?APIKEY=<api key>");
    CHECK(Newznab::safeFileName("a/b:c*d?.") == "a_b_c_d_");
    CHECK(Newznab::safeFileName("") == "download");
    CHECK(Newznab::safeFileName("con") == "download_con");
    CHECK(Newznab::looksLikeNzb(sNzb));
    CHECK(!Newznab::looksLikeNzb(errorXml(300, "x")));
    QTemporaryDir tmp;
    QFile f(QDir(tmp.path()).filePath("x.nzb"));
    f.open(QIODevice::WriteOnly);
    f.close();
    CHECK(Newznab::uniquePath(tmp.path(), "x.nzb").endsWith("x (2).nzb"));
    CHECK(Newznab::uniquePath(tmp.path(), "y.nzb").endsWith("y.nzb"));

    // ---- a fake indexer ----
    FakeIndexer fake;
    NewznabClient client;
    client.setTimeout(1500);
    Newznab::Indexer local{"Local", fake.address(), "goodkey", true};

    bool done = false;
    QList<Newznab::Category> gotCats;
    QString gotErr;
    QObject::connect(&client, &NewznabClient::capsDone, [&](const QString &, const QList<Newznab::Category> &c, const QString &e){ gotCats = c; gotErr = e; done = true; });
    client.caps(local);
    waitFor([&](){ return done; });
    CHECK(done && gotErr.isEmpty() && gotCats.size() == 4);

    done = false;
    Newznab::Indexer badKey = local;
    badKey.apiKey = "wrong";
    client.caps(badKey);
    waitFor([&](){ return done; });
    CHECK(done && gotErr.contains("API key"));

    Newznab::Page gotPage;
    QObject::connect(&client, &NewznabClient::searchDone, [&](const Newznab::Page &p){ gotPage = p; done = true; });
    done = false;
    client.search(local, "bunny", 2000);
    waitFor([&](){ return done; });
    CHECK(done && gotPage.error.isEmpty() && gotPage.results.size() == 2);
    CHECK(fake.lastQuery.contains("q=bunny") && fake.lastQuery.contains("cat=2000"));

    // a new search drops the one still running: only one answer comes
    int answers = 0;
    QObject::connect(&client, &NewznabClient::searchDone, [&](const Newznab::Page &){ ++answers; });
    done = false;
    client.search(local, "slow", 0);
    QTimer::singleShot(200, [&](){ client.abortSearches(); client.search(local, "bunny", 0); });
    waitFor([&](){ return done; });
    waitFor([](){ return false; }, 2000);
    CHECK(done && answers == 1 && gotPage.error.isEmpty() && gotPage.results.size() == 2);

    done = false;
    client.search(local, "limit", 0);
    waitFor([&](){ return done; });
    CHECK(done && gotPage.error.contains("limit"));

    done = false;
    client.search(local, "slow", 0);
    waitFor([&](){ return done; });
    CHECK(done && gotPage.error.contains("did not answer"));

    done = false;
    Newznab::Indexer notFound{"NF", fake.address("/notfound"), "goodkey", true};
    client.search(notFound, "x", 0);
    waitFor([&](){ return done; });
    CHECK(done && gotPage.error.contains("404"));

    done = false;
    Newznab::Indexer web{"Web", fake.address("/web"), "goodkey", true};
    client.search(web, "x", 0);
    waitFor([&](){ return done; });
    CHECK(done && !gotPage.error.isEmpty());

    done = false;
    Newznab::Indexer closed{"Closed", "http://127.0.0.1:1", "goodkey", true};
    client.search(closed, "x", 0);
    waitFor([&](){ return done; });
    CHECK(done && gotPage.error.startsWith("Connection error") && !gotPage.error.contains("goodkey"));

    // download of the NZB
    QString savedPath, saveErr;
    QObject::connect(&client, &NewznabClient::nzbSaved, [&](const QString &p, const QString &e){ savedPath = p; saveErr = e; done = true; });
    Newznab::Result item;
    item.title = "Big.Buck.Bunny: 1080p";
    item.nzbUrl = fake.address("/getnzb/abc.nzb");
    done = false;
    client.saveNzb(local, item, tmp.path() + "/nzb");
    waitFor([&](){ return done; });
    CHECK(done && saveErr.isEmpty() && savedPath.endsWith("Big.Buck.Bunny_ 1080p.nzb"));
    CHECK(QFile(savedPath).size() == sNzb.size());
    done = false;
    client.saveNzb(local, item, tmp.path() + "/nzb");
    waitFor([&](){ return done; });
    CHECK(done && savedPath.endsWith("Big.Buck.Bunny_ 1080p (2).nzb"));

    item.nzbUrl = fake.address("/api?t=get&id=gone");
    done = false;
    client.saveNzb(local, item, tmp.path() + "/nzb");
    waitFor([&](){ return done; });
    CHECK(done && savedPath.isEmpty() && saveErr.contains("any more"));

    if (failures)
        std::cerr << failures << " failure(s)\n";
    else
        std::cout << "newznab: all the checks passed\n";
    return failures ? 1 : 0;
}
