#include "GroupSearch.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <iostream>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAILED line " << __LINE__ << ": " #cond "\n"; ++failures; } } while (0)

//! a fake news server; \a mode: "ok", "none", "unsupported", "auth", "silent", "bad", "many"
class FakeServer : public QTcpServer
{
public:
    QString mode = "ok";
    QStringList received;

    FakeServer()
    {
        connect(this, &QTcpServer::newConnection, this, [this](){
            QTcpSocket *s = nextPendingConnection();
            if (mode == "silent")
                return; // no greeting
            s->write(mode == "bad" ? "400 service unavailable\r\n" : "200 hello\r\n");
            connect(s, &QTcpSocket::readyRead, s, [this, s](){
                while (s->canReadLine())
                {
                    const QString line = QString::fromUtf8(s->readLine()).trimmed();
                    received << line;
                    if (line.startsWith("AUTHINFO USER"))
                        s->write("381 password\r\n");
                    else if (line.startsWith("AUTHINFO PASS"))
                        s->write(line.endsWith("good") ? "281 ok\r\n" : "481 no\r\n");
                    else if (line.startsWith("LIST ACTIVE"))
                    {
                        if (mode == "unsupported")
                            s->write("500 unknown command\r\n");
                        else if (mode == "none")
                            s->write("215 list\r\n.\r\n");
                        else if (mode == "many")
                        {
                            s->write("215 list\r\n");
                            for (int i = 0; i < 200; ++i)
                                s->write(QString("alt.binaries.tv%1 0000000100 0000000001 y\r\n").arg(i).toUtf8());
                            s->write(".\r\n");
                        }
                        else
                            s->write("215 list\r\nalt.binaries.teevee 0000001000 0000000001 y\r\nalt.binaries.tv 0000000050 0000000050 y\r\nalt.binaries.nostats y\r\n.\r\n");
                    }
                    else if (line == "QUIT")
                        s->write("205 bye\r\n");
                }
            });
        });
    }
};

struct Result { int status = -1; QString message; QList<GroupSearch::Group> groups; bool got = false; };

static Result run(GroupSearch &search, const NntpServerParams &srv, const QString &text, int maxMs = 5000)
{
    Result r;
    QEventLoop loop;
    QObject::connect(&search, &GroupSearch::finished, &loop, [&](const QString &, const QList<GroupSearch::Group> &g, int status, const QString &msg){
        r.status = status; r.message = msg; r.groups = g; r.got = true; loop.quit();
    });
    QTimer::singleShot(maxMs, &loop, &QEventLoop::quit);
    search.search(srv, text);
    loop.exec();
    QObject::disconnect(&search, &GroupSearch::finished, &loop, nullptr);
    return r;
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);

    // the text
    CHECK(GroupSearch::pattern("TeeVee") == "*teevee*");
    CHECK(GroupSearch::pattern("  alt.binaries  ") == "*alt.binaries*");
    CHECK(GroupSearch::pattern("te").isEmpty());          // too short
    CHECK(GroupSearch::pattern("a b c").isEmpty());       // strange characters
    CHECK(GroupSearch::pattern("*tv*").isEmpty());        // no wildcard from the user
    GroupSearch::Group g;
    CHECK(GroupSearch::parseLine("alt.binaries.test 0000000020 0000000010 y", g) && g.name == "alt.binaries.test" && g.articles == 11);
    CHECK(GroupSearch::parseLine("alt.binaries.test y", g) && g.articles == -1);
    CHECK(!GroupSearch::parseLine("", g));

    FakeServer server;
    CHECK(server.listen(QHostAddress::LocalHost));
    NntpServerParams srv("127.0.0.1", server.serverPort());
    GroupSearch search;

    // a normal answer
    Result r = run(search, srv, "tee");
    CHECK(r.got && r.status == GroupSearch::Ok);
    CHECK(r.groups.size() == 3 && r.groups[0].name == "alt.binaries.teevee" && r.groups[0].articles == 1000);
    CHECK(r.groups[1].articles == 1 && r.groups[2].articles == -1);
    CHECK(server.received.contains("LIST ACTIVE *tee*"));

    // no group matches
    server.mode = "none";
    r = run(search, srv, "zzzz");
    CHECK(r.got && r.status == GroupSearch::Ok && r.groups.isEmpty());

    // the server does not know the command
    server.mode = "unsupported";
    r = run(search, srv, "tee");
    CHECK(r.got && r.status == GroupSearch::NotSupported && !r.message.isEmpty());

    // too many: only the first 50
    server.mode = "many";
    r = run(search, srv, "alt");
    CHECK(r.got && r.status == GroupSearch::Ok && r.groups.size() == GroupSearch::sMaxResults);

    // login
    server.mode = "ok";
    NntpServerParams withLogin("127.0.0.1", server.serverPort(), true, "me", "good");
    r = run(search, withLogin, "tee");
    CHECK(r.got && r.status == GroupSearch::Ok && r.groups.size() == 3);
    NntpServerParams wrongLogin("127.0.0.1", server.serverPort(), true, "me", "bad");
    r = run(search, wrongLogin, "tee");
    CHECK(r.got && r.status == GroupSearch::Failed && r.message.contains("refused"));

    // a server that refuses the connection
    server.mode = "bad";
    r = run(search, srv, "tee");
    CHECK(r.got && r.status == GroupSearch::Failed);

    // a server that does not answer: stopped by the time limit
    server.mode = "silent";
    search.setTimeout(300);
    r = run(search, srv, "tee");
    CHECK(r.got && r.status == GroupSearch::Failed && r.message.contains("in time"));

    // nobody listens
    const quint16 closedPort = server.serverPort();
    server.close();
    r = run(search, NntpServerParams("127.0.0.1", closedPort), "tee");
    CHECK(r.got && r.status == GroupSearch::Failed);

    // a new search cancels the previous one: only the second answers
    CHECK(server.listen(QHostAddress::LocalHost));
    server.mode = "ok";
    NntpServerParams srv2("127.0.0.1", server.serverPort());
    search.setTimeout(5000);
    int answers = 0;
    QString lastText;
    QEventLoop loop;
    QObject::connect(&search, &GroupSearch::finished, &loop, [&](const QString &t, const QList<GroupSearch::Group> &, int, const QString &){
        ++answers; lastText = t; loop.quit();
    });
    search.search(srv2, "first");
    search.search(srv2, "second");
    QTimer::singleShot(3000, &loop, &QEventLoop::quit);
    loop.exec();
    QTimer::singleShot(300, &loop, &QEventLoop::quit);
    loop.exec();
    CHECK(answers == 1 && lastText == "second");

    // a text too short is not sent to the server
    server.received.clear();
    r = run(search, srv2, "ab");
    CHECK(r.got && r.status == GroupSearch::Ok && r.groups.isEmpty() && server.received.isEmpty());

    if (failures)
        return 1;
    std::cout << "GroupSearch: ok\n";
    return 0;
}
