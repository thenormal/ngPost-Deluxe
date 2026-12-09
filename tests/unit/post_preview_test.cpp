// unit test of PostPreview: size of the volumes, number of archives and Articles, par2, temporary space, upload time
#include "PostPreview.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QDir>
#include <cstdio>
#include <string>

static int failures = 0;
static void check(bool cond, const std::string &what)
{
    if (!cond) { std::printf("FAIL %s\n", what.c_str()); ++failures; }
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    const qint64 MB = 1024 * 1024;

    // volume size: the one chosen, or bigger when there would be more volumes than the maximum
    check(PostPreview::volumeSizeMB(1000 * MB, 100, false, 0) == 100, "volume as chosen");
    check(PostPreview::volumeSizeMB(1000 * MB, 100, true, 20) == 100, "maximum not reached");
    check(PostPreview::volumeSizeMB(1000 * MB, 10, true, 20) == 51, "maximum reached: bigger volumes");
    check(PostPreview::volumeSizeMB(1000 * MB, 0, true, 20) == 51, "no size, a maximum");
    check(PostPreview::volumeSizeMB(1000 * MB, 0, false, 20) == 0, "no size, no maximum: one archive");

    // compressed post with par2
    PostPreview::Input in;
    in.sourceBytes = 1000 * MB;
    in.nbFiles = 3;
    in.nbItems = 1;
    in.compress = true;
    in.rarSizeMB = 100;
    in.par2 = true;
    in.par2Pct = 10;
    in.articleSize = 700 * 1024;
    in.speedBps = 10. * MB;
    in.freeBytesTmp = 5000 * MB;
    PostPreview::Result r = PostPreview::compute(in);
    check(r.nbVolumes == 10, "10 volumes: " + std::to_string(r.nbVolumes));
    check(r.par2Bytes == 100 * MB, "par2 10 %");
    check(r.uploadBytes == 1100 * MB, "upload = source + par2");
    check(r.tmpNeeded == 1100 * MB, "temporary space = archives + par2");
    check(!r.lowSpace, "enough space");
    check(r.uploadSec == 110, "110 s at 10 MB/s: " + std::to_string(r.uploadSec));
    check(r.nbArticles > 1000 * MB / (700 * 1024), "Articles of the archives and of the par2");

    // not enough space
    in.freeBytesTmp = 1000 * MB;
    check(PostPreview::compute(in).lowSpace, "not enough space");
    in.freeBytesTmp = -1;
    check(!PostPreview::compute(in).lowSpace, "free space unknown: no warning");

    // a speed limit slower than the usual speed is the one used
    in.limitBps = 5. * MB;
    check(PostPreview::compute(in).uploadSec == 220, "limit used");
    in.limitBps = 0.;
    in.speedBps = 0.;
    check(PostPreview::compute(in).uploadSec == -1, "no speed: no time");

    // no compression: no archive, only the par2 files in the temporary folder
    in.compress = false;
    in.speedBps = 10. * MB;
    r = PostPreview::compute(in);
    check(r.nbVolumes == 0 && r.tmpNeeded == 100 * MB, "files as they are");
    in.par2 = false;
    r = PostPreview::compute(in);
    check(r.tmpNeeded == 0 && r.uploadBytes == 1000 * MB && !r.lowSpace, "nothing in the temporary folder");

    // measure: a folder is read with all it contains
    QTemporaryDir dir;
    QDir(dir.path()).mkpath("sub/deep");
    { QFile f(dir.filePath("a.bin")); f.open(QIODevice::WriteOnly); f.write(QByteArray(100, 'a')); }
    { QFile f(dir.filePath("sub/b.bin")); f.open(QIODevice::WriteOnly); f.write(QByteArray(200, 'b')); }
    { QFile f(dir.filePath("sub/deep/c.bin")); f.open(QIODevice::WriteOnly); f.write(QByteArray(300, 'c')); }
    qint64 bytes = 0;
    int nb = 0;
    PostPreview::measure(QFileInfoList() << QFileInfo(dir.path()), bytes, nb);
    check(bytes == 600 && nb == 3, "folder measured: " + std::to_string(bytes));
    PostPreview::measure(QFileInfoList() << QFileInfo(dir.filePath("a.bin")), bytes, nb);
    check(bytes == 100 && nb == 1, "one file");

    check(!PostPreview::lines(PostPreview::compute(in)).isEmpty(), "text lines");

    if (failures == 0)
        std::printf("post_preview_test: OK\n");
    return failures ? 1 : 0;
}
