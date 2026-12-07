#include "SavedSearches.h"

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

static Newznab::Result post(const QString &title, qint64 size = 1000000000, const QString &group = "alt.binaries.test")
{
    Newznab::Result r;
    r.title = title;
    r.size  = size;
    r.group = group;
    r.date  = QDateTime::currentDateTimeUtc().addSecs(-3600);
    return r;
}

//! a fake indexer: answers t=search with the titles of "titles" (key "k1"); "fail" in the address: error 100
class FakeIndexer : public QObject
{
public:
    QTcpServer  server;
    QStringList titles;
    int         requests = 0;

    FakeIndexer()
    {
        server.listen(QHostAddress::LocalHost, 0);
        connect(&server, &QTcpServer::newConnection, this, [this](){
            while (QTcpSocket *s = server.nextPendingConnection())
            {
                connect(s, &QTcpSocket::readyRead, s, [this, s](){
                    const QByteArray req = s->readAll();
                    const QUrl url(QString::fromLatin1("http://x") + QString::fromLatin1(req.split(' ').value(1)));
                    const QUrlQuery q(url);
                    ++requests;
                    QByteArray body;
                    if (q.queryItemValue("apikey") != "k1")
                        body = R"(<?xml version="1.0"?><error code="100" description="Incorrect user credentials"/>)";
                    else
                    {
                        body = R"(<?xml version="1.0"?><rss xmlns:newznab="http://www.newznab.com/DTD/2010/feeds/attributes/"><channel>)";
                        body += "<newznab:response offset=\"0\" total=\"" + QByteArray::number(titles.size()) + "\"/>";
                        int n = 0;
                        for (const QString &t : titles)
                        {
                            ++n;
                            body += "<item><title>" + t.toUtf8() + "</title><guid>g" + QByteArray::number(n) + "</guid>"
                                    "<link>http://x/getnzb/" + QByteArray::number(n) + "</link>"
                                    "<pubDate>" + QDateTime::currentDateTimeUtc().addSecs(-60).toString(Qt::RFC2822Date).toLatin1() + "</pubDate>"
                                    "<newznab:attr name=\"size\" value=\"1000000000\"/>"
                                    "<newznab:attr name=\"group\" value=\"alt.binaries.test\"/></item>";
                        }
                        body += "</channel></rss>";
                    }
                    s->write("HTTP/1.1 200 OK\r\nContent-Type: application/xml\r\nContent-Length: " + QByteArray::number(body.size())
                             + "\r\nConnection: close\r\n\r\n" + body);
                    s->disconnectFromHost();
                });
                connect(s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
            }
        });
    }
    Newznab::Indexer indexer(const QString &name, const QString &key = "k1") const
    {
        Newznab::Indexer idx;
        idx.name = name;
        idx.url = QString("http://127.0.0.1:%1").arg(server.serverPort());
        idx.apiKey = key;
        return idx;
    }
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

    // ---- new posts: the same post with other dots or case is not new, the filters are applied
    SavedSearches::Search s;
    s.filters.minSize = 500000000;
    QStringList added = SavedSearches::addNew(s, {post("Big.Buck.Bunny.1080p"), post("big buck bunny 1080p"), post("Small", 1000)});
    CHECK(added.size() == 1 && s.seen.size() == 1 && s.fresh.size() == 1);
    added = SavedSearches::addNew(s, {post("Big.Buck.Bunny.1080p"), post("Big.Buck.Bunny.2160p")});
    CHECK(added.size() == 1 && s.seen.size() == 2 && s.fresh.size() == 2);

    // ---- json
    s.id = 7;
    s.name = "Bunny";
    s.indexer = "Idx";
    s.query = "bunny";
    s.category = 2000;
    s.filters.maxAgeDays = 3;
    s.filters.group = "movies";
    s.filters.minFiles = 10;
    s.lastCheck = QDateTime(QDate(2026, 12, 7), QTime(8, 0), Qt::UTC);
    s.lastError = "x";
    const SavedSearches::Search back = SavedSearches::Search::fromJson(s.toJson());
    CHECK(back.id == 7 && back.name == "Bunny" && back.indexer == "Idx" && back.query == "bunny" && back.category == 2000);
    CHECK(back.filters.minSize == 500000000 && back.filters.maxAgeDays == 3 && back.filters.group == "movies" && back.filters.minFiles == 10);
    CHECK(back.seen == s.seen && back.fresh == s.fresh && back.lastCheck == s.lastCheck && back.lastError == "x");

    // ---- file, add, markSeen, rename, remove, hours
    QTemporaryDir dir;
    const QString path = dir.filePath("ngPost_searches.json");
    {
        SavedSearches list;
        list.setFile(path);
        CHECK(list.searches().isEmpty() && list.hours() == SavedSearches::sDefaultHours);
        SavedSearches::Search a;
        a.query = "bunny";
        const int id = list.add(a, {post("Bunny.One"), post("Bunny.Two")});
        CHECK(id > 0 && list.searches().size() == 1);
        CHECK(list.searches().first().name == "bunny");                 // the text is the name when none is given
        CHECK(list.searches().first().seen.size() == 2 && list.searches().first().fresh.isEmpty());
        CHECK(list.searches().first().lastCheck.isValid());
        list.rename(id, "  My bunny ");
        list.setHours(30);
        CHECK(list.hours() == 24);
        list.setHours(2);
    }
    {
        SavedSearches list;
        list.setFile(path);
        CHECK(list.searches().size() == 1 && list.searches().first().name == "My bunny" && list.hours() == 2);
        SavedSearches::Search b;
        b.query = "other";
        const int id2 = list.add(b, {});
        CHECK(id2 != list.searches().first().id);
        list.remove(list.searches().first().id);
        CHECK(list.searches().size() == 1 && list.searches().first().id == id2);
    }

    // ---- checks with a fake indexer
    FakeIndexer fake;
    fake.titles = QStringList() << "Bunny.One" << "Bunny.Two";
    const QString path2 = dir.filePath("checks.json");
    SavedSearches list;
    list.setFile(path2);
    list.setTimeout(3000);
    list.setIndexers({fake.indexer("A"), fake.indexer("B")});
    SavedSearches::Search all;
    all.query = "bunny";
    const int idAll = list.add(all, {post("Bunny.One")});
    SavedSearches::Search onlyA;
    onlyA.query = "bunny";
    onlyA.indexer = "A";
    onlyA.name = "only A";
    const int idA = list.add(onlyA, {post("Bunny.One"), post("Bunny.Two")});

    QList<QPair<int, int>> founds;
    QObject::connect(&list, &SavedSearches::found, [&](int id, const QString &, int count){ founds << qMakePair(id, count); });

    // nothing due just after saving
    fake.requests = 0;
    list.checkDue();
    CHECK(!list.isChecking() && fake.requests == 0);

    // check now: "all" asks the two indexers, the same new post on both counts once
    list.checkNow();
    CHECK(list.isChecking());
    waitFor([&](){ return !list.isChecking(); });
    CHECK(fake.requests == 3);
    CHECK(founds.size() == 1 && founds.first() == qMakePair(idAll, 1));
    CHECK(list.searches().at(list.indexOf(idAll)).fresh == (QStringList() << Newznab::postKey(post("Bunny.Two"))));
    CHECK(list.searches().at(list.indexOf(idA)).fresh.isEmpty());
    CHECK(list.totalFresh() == 1);

    // a new post later: both searches see it; checked again, nothing more
    fake.titles << "Bunny.Three";
    founds.clear();
    list.checkNow();
    waitFor([&](){ return !list.isChecking(); });
    CHECK(founds.size() == 2 && list.totalFresh() == 3);
    founds.clear();
    list.checkNow(idA);
    waitFor([&](){ return !list.isChecking(); });
    CHECK(founds.isEmpty() && list.totalFresh() == 3);

    // opened: not new anymore, and saved in the file
    list.markSeen(idAll);
    CHECK(list.totalFresh() == 1);
    {
        QFile f(path2);
        f.open(QIODevice::ReadOnly);
        const QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();
        CHECK(root.value("searches").toArray().size() == 2);
    }

    // due after the hours: a search checked 7 hours ago is checked again
    list.setHours(6);
    fake.requests = 0;
    list.checkDue(QDateTime::currentDateTimeUtc().addSecs(7 * 3600));
    waitFor([&](){ return !list.isChecking(); });
    CHECK(fake.requests == 3);

    // wrong key: error remembered, no notice; indexer not enabled anymore: error
    list.setIndexers({fake.indexer("A", "bad")});
    founds.clear();
    list.checkNow();
    waitFor([&](){ return !list.isChecking(); });
    CHECK(founds.isEmpty());
    CHECK(!list.searches().at(list.indexOf(idA)).lastError.isEmpty());
    list.setIndexers({});
    list.checkNow(idA);
    waitFor([&](){ return !list.isChecking(); });
    CHECK(list.searches().at(list.indexOf(idA)).lastError.contains("not enabled"));

    if (failures)
    {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "saved_searches_test: all the checks passed\n";
    return 0;
}
