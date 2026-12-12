#include "PostQueue.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <iostream>

#define CHECK(c) do { if (!(c)) { std::cerr << "FAILED line " << __LINE__ << ": " #c << std::endl; return 1; } } while (0)

static QJsonObject entry(int i)
{
    QJsonObject e;
    e.insert("id", QString("id-%1").arg(i));
    e.insert("nzb", QString("/nzb/post%1.nzb").arg(i));
    return e;
}

static QStringList idsInFile(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    QStringList ids;
    for (const QJsonValue &v : QJsonDocument::fromJson(f.readAll()).object().value("posts").toArray())
        ids << v.toObject().value("id").toString();
    return ids;
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString path = dir.filePath("queue.json");
    const int n = 2000;

    {
        PostQueue queue;
        QString error;
        CHECK(queue.open(path, error));

        // a long list in a batch: nothing is written until the end, and it is fast (put + reorder for each post)
        QElapsedTimer timer;
        timer.start();
        {
            PostQueue::Batch batch(&queue);
            QStringList order;
            for (int i = 0; i < n; ++i)
            {
                queue.put(entry(i));
                order << QString("id-%1").arg(i);
                queue.reorder(order);
                if (i == 10)
                    CHECK(!QFile::exists(path)); // not written in the middle of the batch
            }
            CHECK(queue.inBatch());
        }
        std::cout << n << " posts in " << timer.elapsed() << " ms" << std::endl;
        CHECK(timer.elapsed() < 5000); // was minutes: the file was written twice per post and the order was computed in n*n
        CHECK(!queue.inBatch());
        CHECK(idsInFile(path).size() == n); // written once, at the end of the batch

        // the order: the ids given first, then the others in their order; unknown and repeated ids are ignored
        queue.reorder({"id-5", "id-3", "nothing", "id-5"});
        const QStringList ids = idsInFile(path);
        CHECK(ids.size() == n);
        CHECK(ids.at(0) == "id-5" && ids.at(1) == "id-3" && ids.at(2) == "id-0" && ids.at(3) == "id-1" && ids.at(4) == "id-2" && ids.at(5) == "id-4");

        // the same order: the file is not written again
        QFile::remove(path);
        queue.reorder(ids);
        CHECK(!QFile::exists(path));

        // the queue is closed in the middle of a batch: the changes are written
        queue.beginBatch();
        queue.remove("id-5");
    }
    {
        const QStringList ids = idsInFile(path);
        CHECK(ids.size() == n - 1 && !ids.contains("id-5"));
    }

    // nested batches: written at the end of the outer one
    {
        PostQueue queue;
        QString error;
        CHECK(queue.open(path, error));
        queue.beginBatch();
        queue.beginBatch();
        queue.put(entry(n + 1));
        queue.endBatch();
        CHECK(idsInFile(path).size() == n - 1);
        queue.endBatch();
        CHECK(idsInFile(path).size() == n);
    }
    return 0;
}
