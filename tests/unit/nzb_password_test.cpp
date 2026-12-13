#include "NzbPassword.h"

#include <QCoreApplication>
#include <QFile>
#include <QTemporaryDir>
#include <iostream>

#define CHECK(c) do { if (!(c)) { std::cerr << "FAILED line " << __LINE__ << ": " #c << std::endl; return 1; } } while (0)

static QString write(const QTemporaryDir &dir, const QString &name, const QString &content)
{
    const QString path = dir.filePath(name);
    QFile f(path);
    if (f.open(QIODevice::WriteOnly))
        f.write(content.toUtf8());
    return path;
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QTemporaryDir dir;
    CHECK(dir.isValid());

    const QString top = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<nzb xmlns=\"http://www.newzbin.com/DTD/2003/nzb\">\n";
    const QString file = "<file poster=\"a@b.c\" date=\"1\" subject=\"x\"><groups><group>alt.binaries.test</group></groups>"
                         "<segments><segment bytes=\"1\" number=\"1\">id@x</segment></segments></file>\n</nzb>\n";

    // the way ngPost writes it (other meta before, special characters of the password kept as they are)
    CHECK(NzbPassword::read(write(dir, "a.nzb", top + "  <head>\n    <meta type=\"category\">Movies</meta>\n"
                                  "    <meta type=\"password\">aB3dE9xQ&Kp7#mZ2</meta>\n  </head>\n\n" + file)) == "aB3dE9xQ&Kp7#mZ2");
    // a password with spaces and accents
    CHECK(NzbPassword::read(write(dir, "b.nzb", top + "<head><meta type=\"password\">Café secret 42</meta></head>" + file)) == "Café secret 42");
    // escaped XML characters (other programs)
    CHECK(NzbPassword::read(write(dir, "b2.nzb", top + "<head><meta type=\"password\">x&amp;y&lt;z&gt;</meta></head>" + file)) == "x&y<z>");
    // no head, a head without password
    CHECK(NzbPassword::read(write(dir, "c.nzb", top + file)).isEmpty());
    CHECK(NzbPassword::read(write(dir, "d.nzb", top + "<head><meta type=\"category\">x</meta></head>" + file)).isEmpty());
    // a "password" outside of the head (in the first file) is not the one of the post
    CHECK(NzbPassword::read(write(dir, "e.nzb", top + file.left(file.indexOf("</file>")) + "<meta type=\"password\">nope</meta></file>\n</nzb>\n")).isEmpty());
    // a big NZB: only the beginning is read, the password of the head is found
    QString big = top + "<head><meta type=\"password\">BigOne</meta></head>\n";
    for (int i = 0; i < 20000; ++i)
        big += file;
    CHECK(NzbPassword::read(write(dir, "f.nzb", big)) == "BigOne");
    // missing file, empty path
    CHECK(NzbPassword::read(dir.filePath("none.nzb")).isEmpty());
    CHECK(NzbPassword::read(QString()).isEmpty());

    std::cout << "ok" << std::endl;
    return 0;
}
