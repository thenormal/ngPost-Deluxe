#include "NzbEditor.h"

#include <QCoreApplication>
#include <QFile>
#include <QTemporaryDir>
#include <iostream>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAILED line " << __LINE__ << ": " #cond "\n"; ++failures; } } while (0)

static NzbEditor::File makeFile(int num, int total, const QString &name, int nbArticles, qint64 articleBytes, const QString &idPrefix)
{
    NzbEditor::File f;
    f.poster  = "ngPost <ngPost@somewhere.com>";
    f.date    = "1565794820";
    f.subject = QString("[%1/%2] - \"%3\" yEnc (1/%4) %5").arg(num).arg(total).arg(name).arg(nbArticles).arg(nbArticles * articleBytes);
    f.groups << "alt.binaries.test" << "alt.binaries.other";
    for (int i = 1; i <= nbArticles; ++i)
    {
        NzbEditor::Segment s;
        s.number = i;
        s.bytes  = articleBytes;
        s.id     = QString("%1.%2@ngPost").arg(idPrefix).arg(i);
        f.segments << s;
    }
    return f;
}

static NzbEditor::Nzb makeNzb(const QString &title, const QString &pass, const QString &prefix, int nbFiles)
{
    NzbEditor::Nzb n;
    if (!title.isEmpty()) n.setMeta("title", title);
    if (!pass.isEmpty())  n.setMeta("password", pass);
    for (int i = 1; i <= nbFiles; ++i)
        n.files << makeFile(i, nbFiles, QString("%1_file%2.rar").arg(prefix).arg(i), 3, 1000, QString("%1f%2").arg(prefix).arg(i));
    return n;
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir dir;
    QString error;

    // write then read again: nothing is lost (special characters in the title and the file name too)
    NzbEditor::Nzb a = makeNzb("Movie & <Co> \"one\"", "p@ss<word>", "a", 4);
    a.files[0].subject = "[1/4] - \"na&me<1>.rar\" yEnc (1/3) 3000";
    const QString pathA = dir.filePath("a.nzb");
    CHECK(NzbEditor::write(a, pathA, error));
    NzbEditor::Nzb ra;
    CHECK(NzbEditor::read(pathA, ra, error));
    CHECK(ra.title() == "Movie & <Co> \"one\"");
    CHECK(ra.password() == "p@ss<word>");
    CHECK(ra.files.size() == 4);
    CHECK(ra.files[0].name() == "na&me<1>.rar");
    CHECK(ra.nbArticles() == 12);
    CHECK(ra.bytes() == 12000);
    CHECK(ra.files[2].segments[1].id == "af3.2@ngPost");
    CHECK(ra.groups() == (QStringList() << "alt.binaries.test" << "alt.binaries.other"));

    // the file is also readable by the reader of the check
    QFile f(pathA);
    CHECK(f.open(QIODevice::ReadOnly));
    const QByteArray raw = f.readAll();
    CHECK(raw.contains("<nzb xmlns=\"http://www.newzbin.com/DTD/2003/nzb\">"));
    CHECK(raw.contains("<meta type=\"password\">p@ss&lt;word&gt;</meta>"));

    // a wrong file
    QFile bad(dir.filePath("bad.nzb"));
    CHECK(bad.open(QIODevice::WriteOnly));
    bad.write("<nzb><file subject=\"x\"><segments><segment bytes=\"1\" number=\"1\">id</segment>");
    bad.close();
    NzbEditor::Nzb rb;
    CHECK(!NzbEditor::read(dir.filePath("bad.nzb"), rb, error));
    CHECK(!NzbEditor::read(dir.filePath("missing.nzb"), rb, error));

    // title and password: changed, added, removed
    NzbEditor::Nzb t = ra;
    t.setMeta("title", "New");
    t.setMeta("password", QString());
    t.setMeta("category", "tv");
    CHECK(t.title() == "New" && t.password().isEmpty() && t.meta_("category") == "tv");
    CHECK(ra.password() == "p@ss<word>"); // the original is a copy: untouched

    // merge: files in the order, the head of the first one, numbering of the subjects rewritten
    NzbEditor::Nzb b = makeNzb("Other", "", "b", 3);
    NzbEditor::Nzb m = NzbEditor::merge(QList<NzbEditor::Nzb>() << ra << b);
    CHECK(m.files.size() == 7);
    CHECK(m.title() == ra.title());
    const QString pathM = dir.filePath("m.nzb");
    CHECK(NzbEditor::write(m, pathM, error));
    NzbEditor::Nzb rm;
    CHECK(NzbEditor::read(pathM, rm, error));
    CHECK(rm.files[0].subject.startsWith("[1/7]"));
    CHECK(rm.files[6].subject.startsWith("[7/7]"));
    CHECK(rm.nbArticles() == 21);

    // split by number of files
    NzbEditor::SplitOptions byCount;
    byCount.maxFiles = 3;
    QList<NzbEditor::Nzb> parts = NzbEditor::split(m, byCount);
    CHECK(parts.size() == 3);
    CHECK(parts[0].files.size() == 3 && parts[1].files.size() == 3 && parts[2].files.size() == 1);
    CHECK(parts[1].title() == "Movie & <Co> \"one\" (part 2/3)");
    CHECK(parts[1].password() == "p@ss<word>");
    // split then merge gives the same files
    NzbEditor::Nzb back = NzbEditor::merge(parts);
    CHECK(back.files.size() == m.files.size());
    for (int i = 0; i < m.files.size(); ++i)
        CHECK(back.files[i].key() == m.files[i].key());

    // split by size: files of 3000 bytes, 7000 max = 2 per part; a file bigger than the limit stays alone
    NzbEditor::SplitOptions bySize;
    bySize.maxBytes = 7000;
    parts = NzbEditor::split(m, bySize);
    CHECK(parts.size() == 4);
    CHECK(parts[0].files.size() == 2 && parts[3].files.size() == 1);
    bySize.maxBytes = 100;
    parts = NzbEditor::split(m, bySize);
    CHECK(parts.size() == 7);
    // both limits: the first reached closes the part
    NzbEditor::SplitOptions both;
    both.maxFiles = 2;
    both.maxBytes = 100000;
    CHECK(NzbEditor::split(m, both).size() == 4);
    // nothing to split: one part, the title untouched
    NzbEditor::SplitOptions big;
    big.maxFiles = 100;
    parts = NzbEditor::split(m, big);
    CHECK(parts.size() == 1 && parts[0].title() == m.title());

    // duplicates: the same files twice (same Articles), and a file posted again (other Message-IDs)
    NzbEditor::Nzb d = makeNzb("D", "", "d", 3);
    d.files << d.files[0];                                         // identical to the first
    d.files << makeFile(5, 5, "d_file2.rar", 3, 1000, "again");    // same name and size as the second, other ids
    QList<QList<int>> dup = NzbEditor::duplicates(d, NzbEditor::DuplicateMode::Identical);
    CHECK(dup.size() == 1 && dup[0] == (QList<int>() << 0 << 3));
    dup = NzbEditor::duplicates(d, NzbEditor::DuplicateMode::SameNameAndSize);
    CHECK(dup.size() == 2);
    CHECK(dup[1] == (QList<int>() << 1 << 4));
    NzbEditor::Nzb cleaned = NzbEditor::removeFiles(d, QSet<int>() << 3);
    CHECK(cleaned.files.size() == 4 && cleaned.title() == "D");
    CHECK(NzbEditor::duplicates(cleaned, NzbEditor::DuplicateMode::Identical).isEmpty());
    CHECK(NzbEditor::duplicates(makeNzb("", "", "z", 3), NzbEditor::DuplicateMode::SameNameAndSize).isEmpty());

    // new file names: never an existing file
    CHECK(NzbEditor::freePath(pathA, "_merged") == dir.filePath("a_merged.nzb"));
    QFile exists(dir.filePath("a_merged.nzb"));
    CHECK(exists.open(QIODevice::WriteOnly));
    exists.close();
    CHECK(NzbEditor::freePath(pathA, "_merged") == dir.filePath("a_merged_2.nzb"));

    if (failures)
        return 1;
    std::cout << "NzbEditor: ok\n";
    return 0;
}
