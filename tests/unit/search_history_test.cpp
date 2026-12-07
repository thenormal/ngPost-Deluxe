#include "SearchHistory.h"

#include <QCoreApplication>
#include <QFile>
#include <QTemporaryDir>
#include <iostream>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAILED line " << __LINE__ << ": " #cond "\n"; ++failures; } } while (0)

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir dir;
    const QString file = dir.filePath("hist.json");

    SearchHistory h;
    h.setFile(file);
    CHECK(h.queries().isEmpty());
    CHECK(!h.add("   "));
    CHECK(h.add("ubuntu iso"));
    CHECK(h.add("debian  12"));                 // extra spaces removed
    CHECK(h.queries() == (QStringList() << "debian 12" << "ubuntu iso"));
    CHECK(!h.add("debian 12"));                 // same as the first: nothing changes
    CHECK(h.add("UBUNTU ISO"));                 // same text without case: moved first, not doubled
    CHECK(h.queries() == (QStringList() << "UBUNTU ISO" << "debian 12"));

    // kept after a restart
    SearchHistory h2;
    h2.setFile(file);
    CHECK(h2.queries() == h.queries());

    // the 50 last ones only
    for (int i = 0; i < 80; ++i)
        h2.add(QString("search %1").arg(i));
    CHECK(h2.queries().size() == SearchHistory::sMax);
    CHECK(h2.queries().first() == "search 79");
    CHECK(h2.queries().last() == "search 30");
    SearchHistory h3;
    h3.setFile(file);
    CHECK(h3.queries().size() == SearchHistory::sMax && h3.queries().first() == "search 79");

    // clear: nothing in memory, no file
    h3.clear();
    CHECK(h3.queries().isEmpty() && !QFile::exists(file));
    SearchHistory h4;
    h4.setFile(file);
    CHECK(h4.queries().isEmpty());

    // a damaged file is ignored, without error
    QFile f(file);
    CHECK(f.open(QIODevice::WriteOnly));
    f.write("not json {");
    f.close();
    SearchHistory h5;
    h5.setFile(file);
    CHECK(h5.queries().isEmpty());
    CHECK(h5.add("again"));

    // without file: only in memory
    SearchHistory m;
    CHECK(m.add("memory") && m.queries().size() == 1);

    if (failures)
        return 1;
    std::cout << "search_history_test: all fine\n";
    return 0;
}
