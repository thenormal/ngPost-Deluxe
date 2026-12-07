#include "AfterPost.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHttpMultiPart>
#include <QNetworkReply>
#include <QTimer>

namespace {
const int sUploadTimeoutMs = 120000;
}

AfterPost::AfterPost(QObject *parent) :
    QObject(parent), _sender(new DownloaderClient(this)), _delays({30000, 120000, 600000})
{
    const int ms = qEnvironmentVariableIntValue("NGPOST_AFTER_RETRY_MS");
    if (ms > 0)
        _delays = {ms, ms, ms};
    connect(_sender, &DownloaderClient::sent, this, [this](const QString &, const QString &, const QString &error, const QString &tag) {
        bool ok = false;
        const int id = tag.toInt(&ok);
        if (ok && _jobs.contains(id))
            _done(id, error);
    });
}

void AfterPost::setUserAgent(const QString &agent)
{
    _userAgent = agent;
    _sender->setUserAgent(agent);
}

QString AfterPost::safeUrl(const QUrl &url)
{
    return url.toDisplayString(QUrl::RemoveUserInfo | QUrl::RemoveQuery);
}

QString AfterPost::destName(Dest dest, const Settings &settings)
{
    switch (dest)
    {
    case Dest::FOLDER:  return tr("the folder %1").arg(QDir::toNativeSeparators(settings.folder));
    case Dest::URL:     return tr("the address %1").arg(safeUrl(settings.url));
    case Dest::PROGRAM: return settings.program.displayName();
    }
    return QString();
}

int AfterPost::deliver(const QString &nzbPath, int postId, const Settings &settings)
{
    QList<Dest> dests;
    if (settings.copy && !settings.folder.trimmed().isEmpty())
        dests << Dest::FOLDER;
    if (settings.upload && settings.url.isValid() && !settings.url.isEmpty())
        dests << Dest::URL;
    if (settings.send && settings.program.isValid())
        dests << Dest::PROGRAM;
    for (Dest d : dests)
    {
        const int id = _nextId++;
        Job job;
        job.postId   = postId;
        job.nzbPath  = nzbPath;
        job.dest     = d;
        job.settings = settings;
        _jobs.insert(id, job);
        _run(id);
    }
    return dests.size();
}

bool AfterPost::copyToFolder(const QString &nzbPath, const QString &folder, QString *dest, QString *error)
{
    QDir dir(folder);
    if (!dir.exists() && !QDir().mkpath(folder))
    {
        *error = tr("the folder cannot be created");
        return false;
    }
    const QFileInfo fi(nzbPath);
    QString path = dir.absoluteFilePath(fi.fileName());
    for (int n = 2; QFileInfo::exists(path) || QFileInfo::exists(path + ".part"); ++n)
        path = dir.absoluteFilePath(QString("%1 (%2).%3").arg(fi.completeBaseName()).arg(n).arg(fi.suffix()));
    const QString part = path + ".part";
    if (!QFile::copy(nzbPath, part))
    {
        *error = QFileInfo::exists(nzbPath) ? tr("the file cannot be written in the folder") : tr("the NZB file is not there anymore");
        QFile::remove(part);
        return false;
    }
    if (!QFile::rename(part, path))
    {
        QFile::remove(part);
        *error = tr("the file cannot be renamed in the folder");
        return false;
    }
    *dest = path;
    return true;
}

void AfterPost::_run(int id)
{
    auto it = _jobs.find(id);
    if (it == _jobs.end() || it->running)
        return;
    it->running = true;
    ++it->tries;
    switch (it->dest)
    {
    case Dest::FOLDER:
    {
        QString dest, error;
        const bool ok = copyToFolder(it->nzbPath, it->settings.folder, &dest, &error);
        // like the network: the answer comes later
        QTimer::singleShot(0, this, [this, id, ok, error](){ _done(id, ok ? QString() : error); });
        break;
    }
    case Dest::URL:
        _upload(id);
        break;
    case Dest::PROGRAM:
        _sender->send(it->settings.program, it->nzbPath, QFileInfo(it->nzbPath).completeBaseName(), QString::number(id));
        break;
    }
}

void AfterPost::_upload(int id)
{
    const Job &job = _jobs[id];
    QFile file(job.nzbPath);
    if (!file.open(QIODevice::ReadOnly))
    {
        QTimer::singleShot(0, this, [this, id](){ _done(id, tr("the NZB file cannot be read")); });
        return;
    }
    const QByteArray nzb = file.readAll();
    const QString fileName = QFileInfo(job.nzbPath).fileName();
    QNetworkReply *reply = nullptr;
    if (job.settings.url.scheme() == "ftp")
    {
        QUrl url = job.settings.url;
        QString path = url.path();
        if (!path.endsWith('/'))
            path += '/';
        url.setPath(path + fileName);
        reply = _netMgr.put(QNetworkRequest(url), nzb);
    }
    else
    {
        QHttpMultiPart *multi = new QHttpMultiPart(QHttpMultiPart::FormDataType);
        QHttpPart part;
        QString name = fileName;
        name.replace('"', '\'');
        part.setHeader(QNetworkRequest::ContentDispositionHeader, QString("form-data; name=\"file\"; filename=\"%1\"").arg(name));
        part.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-nzb");
        part.setBody(nzb);
        multi->append(part);
        QNetworkRequest req(job.settings.url);
        if (!_userAgent.isEmpty())
            req.setRawHeader("User-Agent", _userAgent.toUtf8());
        reply = _netMgr.post(req, multi);
        multi->setParent(reply);
    }
    QTimer *timeout = new QTimer(reply);
    timeout->setSingleShot(true);
    connect(timeout, &QTimer::timeout, reply, &QNetworkReply::abort);
    timeout->start(sUploadTimeoutMs);
    connect(reply, &QNetworkReply::finished, this, [this, id, reply]() {
        QString error;
        if (reply->error() != QNetworkReply::NoError)
            error = reply->error() == QNetworkReply::OperationCanceledError ? tr("no answer") : reply->errorString();
        reply->deleteLater();
        // the error text of Qt can hold the whole address: never the password
        auto it = _jobs.find(id);
        if (it != _jobs.end() && !it->settings.url.password().isEmpty())
            error.replace(it->settings.url.password(), "***");
        _done(id, error);
    });
}

void AfterPost::_done(int id, const QString &error)
{
    auto it = _jobs.find(id);
    if (it == _jobs.end())
        return;
    it->running = false;
    const QString dest = destName(it->dest, it->settings);
    if (error.isEmpty())
    {
        const Job job = *it;
        _jobs.erase(it);
        emit delivered(job.postId, job.nzbPath, dest);
    }
    else if (it->tries <= _delays.size())
    {
        const int delay = _delays.at(it->tries - 1);
        it->timer = new QTimer(this);
        it->timer->setSingleShot(true);
        connect(it->timer, &QTimer::timeout, this, [this, id]() {
            auto j = _jobs.find(id);
            if (j == _jobs.end())
                return;
            if (j->timer)
            {
                j->timer->deleteLater();
                j->timer = nullptr;
            }
            _run(id);
        });
        it->timer->start(delay);
        emit failed(it->postId, it->nzbPath, dest, error, false, (delay + 999) / 1000);
        return;
    }
    else
    {
        const Job job = *it;
        _jobs.erase(it);
        emit failed(job.postId, job.nzbPath, dest, error, true, 0);
    }
    if (_jobs.isEmpty())
        emit idle();
}
