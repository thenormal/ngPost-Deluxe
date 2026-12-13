//========================================================================
//
// Copyright (C) 2020 Matthieu Bruel <Matthieu.Bruel@gmail.com>
// This file is a part of ngPost : https://github.com/mbruel/ngPost
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, version 3..
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program. If not, see <http://www.gnu.org/licenses/>
//
//========================================================================

#include "PostingJob.h"
#include "utils/PostedMover.h"
#include "utils/PostPreview.h"
#include <QSaveFile>
#include <QStorageInfo>
#include <QJsonArray>
#include <QDateTime>
#include "PostQueue.h"
#include "NgPost.h"
#include "NntpConnection.h"
#include "nntp/NntpServerParams.h"
#include "utils/Diagnostics.h"
#include "utils/LatencyStats.h"
#include "utils/NfoWriter.h"
#include "utils/MediaInfoReader.h"
#include <QDirIterator>
#include "nntp/NntpFile.h"
#include "nntp/NntpArticle.h"
#include "ArticleChecker.h"
#include "NzbCheck.h"
#ifdef __USE_HMI__
  #include "hmi/PostingWidget.h"
#endif
#include <cmath>
#include <QDebug>
#include <QProcess>
#include <QRegularExpression>
#include <QThread>
#include "utils/PostList.h"
#include "utils/QueueOrder.h"
#include <QLocale>
#include "utils/SpeedLimiter.h"
#include "utils/ProcessText.h"
#include <QMutex>
#include <QCoreApplication>
#include <QDir>

//! how long we wait for the queued 'file posted' signals once all the connections are closed
static const int sLastFilesTimeoutMs = 10000;

//! Articles that failed on every connection / server are kept (in memory) for a second round, up to this number
static const int sMaxHeldArticles = 200;

//! pause before the second round (30 s; the tests shorten it with NGPOST_SECOND_ROUND_DELAY_MS)
static int secondRoundDelayMs()
{
    bool ok = false;
    int delay = qEnvironmentVariableIntValue("NGPOST_SECOND_ROUND_DELAY_MS", &ok);
    return (ok && delay >= 0) ? delay : 30000;
}

PostingJob::PostingJob(NgPost *ngPost,
                       const QString &nzbFilePath,
                       const QFileInfoList &files,
                       PostingWidget *postWidget,
                       const QList<QString> &grpList,
                       const std::string    &from,
                       bool obfuscateArticles,
                       bool obfuscateFileName,
                       const QString &tmpPath,
                       const QString &rarPath,
                       const QString &rarArgs,
                       uint rarSize,
                       bool useRarMax,
                       uint par2Pct,
                       bool doCompress,
                       bool doPar2,
                       const QString &rarName,
                       const QString &rarPass,
                       bool keepRar,
                       bool delFilesAfterPost,
                       bool overwriteNzb,
                       QObject *parent) :
    QObject (parent),
    _ngPost(ngPost), _files(files), _postWidget(postWidget),

    _extProc(nullptr), _compressDir(nullptr), _limitProcDisplay(false), _nbProcDisp(42),

    _tmpPath(tmpPath), _rarPath(rarPath), _rarArgs(rarArgs), _rarSize(rarSize), _useRarMax(useRarMax), _par2Pct(par2Pct),
    _doCompress(doCompress), _doPar2(doPar2), _rarName(rarName), _rarPass(rarPass), _keepRar(keepRar),
    _splitArchive(false),

    _nntpConnections(), _closedConnections(),

    _nzbName(QFileInfo(nzbFilePath).fileName()),
    _filesToUpload(), _filesInProgress(), _filesFailed(),
    _nbFiles(0), _nbPosted(0),


    _nzbFilePath(nzbFilePath), _nzb(nullptr), _nzbStream(),
    _nntpFile(nullptr), _file(nullptr), _part(0),
    _timeStart(), _totalSize(0), _pauseTimer(), _pauseDuration(0),

    _nbConnections(0), _nbThreads(_ngPost->_nbThreads),
    _nbArticlesUploaded(0), _nbArticlesFailed(0),
    _uploadedSize(0), _nbArticlesTotal(0),
    _stopPosting(0x0), _noMoreFiles(0x0),
    _postStarted(false), _packed(false), _postFinished(false),
    _obfuscateArticles(obfuscateArticles), _obfuscateFileName(obfuscateFileName),
    _delFilesAfterPost(delFilesAfterPost ? 0x1 : 0x0),
    _originalFiles(!postWidget || delFilesAfterPost  || obfuscateFileName ? files : QFileInfoList()),
    _nbInputFiles(files.size()),
    _secureDiskAccess(), _posters(),
    _overwriteNzb(overwriteNzb),
    _grpList(grpList), _from(from),
    _use7z(false), _isPaused(false), _resumeTimer(), _isActiveJob(false),
    _inputFiles(files)
  #ifdef __COMPUTE_IMMEDIATE_SPEED__
    ,_immediateSize(0), _immediateSpeedTimer(), _immediateSpeed("0 B/s"), _useHMI(_ngPost->useHMI())
  #endif
{
#ifdef __DEBUG__
    qDebug() << "[PostingJob] >>>> Construct " << this;
#endif
    connect(this, &PostingJob::startPosting,     this,    &PostingJob::onStartPosting,   Qt::QueuedConnection);
    connect(this, &PostingJob::stopPosting,      this,    &PostingJob::onStopPosting,    Qt::QueuedConnection);
    connect(this, &PostingJob::postingStarted,   _ngPost, &NgPost::onPostingJobStarted,  Qt::QueuedConnection);
    connect(this, &PostingJob::packingDone,      _ngPost, &NgPost::onPackingDone,        Qt::QueuedConnection);
    connect(this, &PostingJob::postingFinished,  _ngPost, &NgPost::onPostingJobFinished, Qt::QueuedConnection);
    connect(this, &PostingJob::noMoreConnection, _ngPost, &NgPost::onPostingJobFinished, Qt::QueuedConnection);

//    connect(this, &PostingJob::scheduleNextArticle, this, &PostingJob::onPrepareNextArticle, Qt::QueuedConnection);

#ifdef __USE_HMI__
#endif

    connect(&_resumeTimer, &QTimer::timeout, this, &PostingJob::onResumeTriggered);
#ifdef __COMPUTE_IMMEDIATE_SPEED__
    if (_useHMI)
        connect(&_immediateSpeedTimer, &QTimer::timeout, this, &PostingJob::onImmediateSpeedComputation, Qt::QueuedConnection);
#endif

    if (ngPost->debugMode())
        _log(NntpConnection::sslSupportInfo());
}

PostingJob::~PostingJob()
{
    _stopSfv();
    if (_nfoDir)
    {   // the NFO of a post that stays in the queue is kept: the post can continue with it
        const bool kept = !_postFinished && _postStarted && (_ngPost->_closingApp || _keepInQueue);
        if (!kept)
            _nfoDir->remove();
        delete _nfoDir;
    }
    _ngPost->postListJobGone(this); // a post deleted before its end (cancelled, or the program is closed)

#ifdef __DEBUG__
    _logAs(NgPost::LOG_DEBUG, "Destructing PostingJob");
    qDebug() << "[PostingJob] <<<< Destruction " << this;
#endif

    if (_ngPost->debugMode())
        _logAs(NgPost::LOG_DEBUG, "Deleting PostingJob");

    if (_compressDir)
    {
        if (hasPostFinishedSuccessfully())
            _cleanCompressDir();
        delete _compressDir;
        _compressDir = nullptr;
    }

    if (_extProc)
        _cleanExtProc();

    qDeleteAll(_filesFailed);
    qDeleteAll(_filesInProgress);
    qDeleteAll(_filesToUpload);
    qDeleteAll(_nntpConnections);
    qDeleteAll(_closedConnections);
    qDeleteAll(_posters);

    if (_nzb)
        delete _nzb;
    if (_file)
        delete _file;
}

void PostingJob::pause()
{
    _log("Pause posting...");
    for (NntpConnection *con : _nntpConnections)
        emit con->killConnection();

    _isPaused = true;
    _pauseTimer.start();
}

void PostingJob::resume()
{
    _log("Resume posting...");
    for (NntpConnection *con : _nntpConnections)
        emit con->startConnection();

    _isPaused = false;
    _pauseDuration += _pauseTimer.elapsed();
}

QString PostingJob::sslSupportInfo()
{
    return NntpConnection::sslSupportInfo();
}

bool PostingJob::supportsSsl()
{
    return NntpConnection::supportsSsl();
}

void PostingJob::onResumeTriggered()
{
    if (_isPaused)
    {
        _log(tr("Try to resume posting"));
        _nntpConnections.swap(_closedConnections);
        _ngPost->resume();
    }
}

#ifdef __COMPUTE_IMMEDIATE_SPEED__
void PostingJob::onImmediateSpeedComputation()
{
    QString power = " ";
    int immediateSpeedDurationMs = NgPost::immediateSpeedDurationMs();
    double bandwidth = 1000. * _immediateSize / immediateSpeedDurationMs;
    if (bandwidth > 1024)
    {
        bandwidth /= 1024;
        power = "k";
    }
    if (bandwidth > 1024)
    {
        bandwidth /= 1024;
        power = "M";
    }

    _immediateSpeed = QString("%1 %2B/s").arg(bandwidth, 6, 'f', 2).arg(power);
    _immediateSize  = 0;
    _immediateSpeedTimer.start(immediateSpeedDurationMs);
}
#endif

void PostingJob::onStartPosting(bool isActiveJob)
{
    _isActiveJob = isActiveJob;
    if (!_jobTimer.isValid())
        _jobTimer.start();
#ifdef __DEBUG__
qDebug() << "[MB_TRACE][Issue#82][PostingJob::onStartPosting] job: " << this
         << ", file: " << nzbName() << " (isActive: " << isActiveJob << ")";
#endif
#ifdef __USE_HMI__
    if (fromGuiForm())
    {
        if (_isRepost)
            _log(tr("<h3>Post again the missing Articles #%1: %2</h3>").arg(_postId).arg(_nzbName));
        else
            _log(tr("<h3>Start Post #%1: %2</h3>").arg(_postId).arg(_nzbName));
    }
    else
#endif
        _logAs(NgPost::LOG_PHASE, QString("\n\n[%1] %2: %3").arg(timestamp()).arg(_isRepost ? tr("Post again the missing Articles") : tr("Start posting")).arg(_nzbName));

    if (_continued)
    {   // the archives, par2 and NFO of the first start are still there: only the missing Articles are posted
        _logAs(NgPost::LOG_PHASE, tr("Continuing the post: %1 Article(s) were already on the server, the files prepared before are used again")
               .arg(_nbAlreadyPosted));
        _packed = true;
        _postFiles();
        return;
    }

    _readMediaInfo();
    _warnLowSpace();

    if (_doCompress)
    {
#ifdef __USE_TMP_RAM__
        if (_ngPost->useTmpRam())
        {
            qint64 sourceSize = 0;
            for (const QFileInfo &fi : _files)
                sourceSize += NgPost::recursiveSize(fi);

            double sourceSizeWithRatio = _ngPost->ramRatio() * sourceSize,
                    availableSize = static_cast<double>(_ngPost->ramAvailable());
            if (sourceSizeWithRatio  <  availableSize)
            {
                _tmpPath = _ngPost->_ramPath;
                _log(tr("Using TMP_RAM path as temporary folder. Post size: %1").arg(
                         humanSize(static_cast<double>(sourceSize))));
            }
            else
            {
                _error(tr("Couldn't use TMP_RAM as there is not enough space: %1 available for a Post with ratio of %2").arg(
                           humanSize(availableSize)).arg(humanSize(sourceSizeWithRatio)));
            }
        }
#endif


#ifdef __DEBUG__
        _logAs(NgPost::LOG_DEBUG, "[PostingJob::onStartPosting] Starting compression...");
#endif
        if (!startCompressFiles(_rarPath, _tmpPath, _rarName, _rarPass, _rarSize))
            emit postingFinished();
    }
    else if (_doPar2)
    {
#ifdef __USE_TMP_RAM__
        if (_ngPost->useTmpRam())
        {
            qint64 sourceSize = 0;
            for (const QFileInfo &fi : _files)
                sourceSize += NgPost::recursiveSize(fi);

            double par2Size = (_ngPost->ramRatio() - 1) * sourceSize,
                    availableSize = static_cast<double>(_ngPost->ramAvailable());
            if (par2Size  <  availableSize)
            {
                _tmpPath = _ngPost->_ramPath;
                _log(tr("Using TMP_RAM path as temporary folder for par2. Post size: %1").arg(
                         humanSize(static_cast<double>(sourceSize))));
            }
            else
            {
                _error(tr("Couldn't use TMP_RAM as there is not enough space: %1 available for a par2 volume using TMP_RAM_RATIO of %2").arg(
                           humanSize(availableSize)).arg(humanSize(par2Size)));
            }
        }
#endif
        if (!startGenPar2(_tmpPath, _rarName, _par2Pct))
            emit postingFinished();
    }
    else
    {
        _packed = true;
        _postFiles();
    }

}


#include "Poster.h"
void PostingJob::_postFiles()
{    
    _postStarted = true;
    _phase = Phase::UPLOADING;
    _diagRegisterPost();
    Diagnostics::instance().event("UPLOAD", QString("start: %1 file(s) (nzb: %2)").arg(_files.size()).arg(_nzbFilePath));

#ifdef __USE_HMI__
#endif

    if (_continued)
    {
        _files.clear();
        for (const ResumeFile &rf : _resumeFiles)
            _files << rf.file;
        if (!_resumeCompressDir.isEmpty() && !_compressDir)
            _compressDir = new QDir(_resumeCompressDir); // cleaned at the end like the first time
    }
    else if (_doCompress)
    {
        QStringList archiveNames;
        _files.clear();
        for (const QFileInfo & file : _compressDir->entryInfoList(QDir::Files, QDir::Name))
        {
            _files << file;
            archiveNames << file.absoluteFilePath();
            if (_ngPost->debugMode())
                _ngPost->_log(QString("  - %1").arg(file.fileName()));
        }
        emit archiveFileNames(archiveNames);
    }
    else if (_doPar2)
    {
        QStringList archiveNames;
        for (const QFileInfo & file : _files)
            archiveNames << file.absoluteFilePath();

        for (const QFileInfo & file : _compressDir->entryInfoList(QDir::Files, QDir::Name))
        {
            _files << file;
            archiveNames << file.absoluteFilePath();
            if (_ngPost->debugMode())
                _ngPost->_log(QString("  - %1").arg(file.fileName()));
        }
        emit archiveFileNames(archiveNames);
    }
    if (!_isRepost && !_continued && _ngPost->_genSfv)
    {   // the CRC32 of the files are computed in a thread (the window stays usable), then _postFilesGo() goes on
        _startSfv();
        return;
    }
    _postFilesGo();
}

void PostingJob::_postFilesGo()
{
    if (!_isRepost && !_continued && _ngPost->_genNfo)
        _prepareNfo();
    _initPosting();
    if (!_isRepost)
    {
        _saveNfoNextToNzb();
        _saveSfvNextToNzb();
        _nzbPathFinal = true;          // _initPosting may have changed it (no overwrite: name_1.nzb)
        _ngPost->queueSaveJob(this);   // so a restart overwrites this nzb and not another one
    }

    if (_nbThreads > QThread::idealThreadCount())
        _nbThreads = QThread::idealThreadCount();

    int  nbPosters = _nbThreads/2, nbCon = _createNntpConnections();
    if (nbPosters < 1)
        nbPosters = 1;
    if (!nbCon)
    {
        _error(tr("Error: there are no NntpConnection..."));
        emit postingFinished();
        return;
    }

    if (_isRepost)
    {
        // nothing to write: the Message-IDs are fixed in the existing nzb when everything is posted
    }
    else if (!_nzb->open(QIODevice::WriteOnly))
    {
        _error(tr("Error: Can't create nzb output file: %1").arg(_nzbFilePath));
        emit postingFinished();
        return ;
    }
    else
    {
        QString tab = _ngPost->space();
        _nzbStream.setDevice(_nzb);
        _nzbStream << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                   << "<!DOCTYPE nzb PUBLIC \"-//newzBin//DTD NZB 1.1//EN\" \"http://www.newzbin.com/DTD/nzb/nzb-1.1.dtd\">\n"
                   << "<nzb xmlns=\"http://www.newzbin.com/DTD/2003/nzb\">\n";

        if (!_rarPass.isEmpty() || _ngPost->_meta.size())
        {
            _nzbStream << tab << "<head>\n";
            for (auto itMeta = _ngPost->_meta.cbegin(); itMeta != _ngPost->_meta.cend() ; ++itMeta)
                _nzbStream << tab << tab << "<meta type=\"" << itMeta.key().toHtmlEscaped() << "\">" << itMeta.value().toHtmlEscaped() << "</meta>\n";
            if (!_rarPass.isEmpty()) // a password with & < > or " must not break the XML of the NZB
                _nzbStream << tab << tab << "<meta type=\"password\">" << QString(_rarPass).toHtmlEscaped() << "</meta>\n";
            _nzbStream << tab << "</head>\n\n";
        }
        _nzbStream << MB_FLUSH;
    }

    if (_continued)
    {
        _writeCompleteFiles();
        if (_filesToUpload.isEmpty())
        {   // everything was posted before the stop: only the nzb had to be written
            _timeStart.start();
            QTimer::singleShot(0, this, [this]() {
                _postFinished = true;
                _finishPosting();
                if (!_verifying)
                    emit postingFinished();
            });
            return;
        }
    }

    // the Articles on the server are saved in the queue from time to time, to continue after a stop
    if (!_isRepost)
    {
        _progressTimer.setInterval(progressSaveMs());
        connect(&_progressTimer, &QTimer::timeout, this, [this]() { _ngPost->queueSaveJob(this); }, Qt::UniqueConnection);
        _progressTimer.start();
    }

    _timeStart.start();

//    QMutexLocker lock(&_secureArticles); // start the connections but they must wait _prepareArticles

    if (nbPosters > nbCon)
        nbPosters = nbCon; // we can't have more thread than available connections


    _posters.reserve(nbPosters);
    int nbConPerPoster = static_cast<int>(std::floor(nbCon / nbPosters));
    int nbExtraCon     = nbCon - nbConPerPoster * nbPosters;
#ifdef __DEBUG__
    qDebug() << "[PostingJob::_postFiles] nbFiles: " << _filesToUpload.size()
             << ", nbPosters: " << nbPosters
             << ", nbCons: " << nbCon
             << " => nbCon per Poster: " << nbConPerPoster
             << " (nbExtraCon: " << nbExtraCon << ")";
#endif


    int conIdx = 0;
    for (ushort posterIdx = 0; posterIdx < nbPosters ; ++posterIdx)
    {
        Poster *poster = new Poster(this, posterIdx);
        _posters.append(poster);
        poster->lockQueue(); // lock queue so the connection will wait before starting building Articles

        for (int i = 0 ; i < nbConPerPoster ; ++i)
            poster->addConnection(_nntpConnections.at(conIdx++));

        if (nbExtraCon-- > 0)
            poster->addConnection(_nntpConnections.at(conIdx++));

        poster->startThreads();
    }

    // Prepare 2 Articles for each connections
    _preparePostersArticles();


#ifdef __COMPUTE_IMMEDIATE_SPEED__
    _immediateSpeedTimer.start(NgPost::immediateSpeedDurationMs());
#endif

    for (Poster *poster : _posters)
        poster->unlockQueue();

    emit postingStarted();

    if (_pauseRequested)
    {   // paused by the user while it was compressed: it stops as soon as the upload starts
        _pauseRequested = false;
        _ngPost->pause();
    }
}



void PostingJob::onStopPosting()
{
    if (_verifying)
    {   // the upload is done: stop the verification, the post ends as "not checked"
        _verifier->abort();
        return;
    }
    if (_sfvThread)
    {   // still computing the CRC32 of the files
        _stopSfv();
        _finishPosting();
        emit postingFinished();
        return;
    }
    if (_extProc)
    {
        _log(tr("killing external process..."));
        _extProc->terminate();
        _extProc->waitForFinished();
    }
    else
    {
        _finishPosting();
        emit postingFinished();
    }
}


void PostingJob::onDisconnectedConnection(NntpConnection *con)
{
    if (MB_LoadAtomic(_stopPosting))
        return; // we're destructing all the connections

    if (!con->hasNoMoreFiles())
        _error(tr("Error: disconnected connection: #%1\n").arg(con->getId()));

    if (_nntpConnections.removeOne(con))
    {
        con->resetErrorCount(); // In case we will resume if we loose all
        _closedConnections.append(con);

        // a Poster that lost all its connections gives its prepared Articles to the other ones
        Poster *poster = con->poster();
        if (poster && !con->hasNoMoreFiles())
        {
            bool posterHasConnection = false;
            for (NntpConnection *other : _nntpConnections)
            {
                if (other->poster() == poster)
                {
                    posterHasConnection = true;
                    break;
                }
            }
            if (!posterHasConnection)
                poster->moveArticlesToRecovery();
        }

        if (_nntpConnections.isEmpty())
        {
            if (con->hasNoMoreFiles())
            {
                // some Articles failed: post them again once (the connections are restarted after a pause)
                if (!_postFinished && _startSecondRoundIfNeeded())
                    return;

                if (!_postFinished && _filesToUpload.isEmpty() && _filesFailed.isEmpty() && _nbPosted < _nbFiles)
                {
                    // Every Article has been sent but the 'all articles posted' signals of the last files
                    // are still queued: they go through their NntpFile first, so they can arrive after this
                    // disconnection. Finishing now would close (and delete) the nzb before those files are
                    // written in it: they would be missing from the nzb, or ngPost would crash when they arrive.
                    // onNntpFilePosted finishes the job when the last one arrives.
                    // Safety net: if they never come, we close the job as before.
                    _waitingLastFiles = true;
                    QTimer::singleShot(sLastFilesTimeoutMs, this, [this]() {
                        if (!_waitingLastFiles || MB_LoadAtomic(_stopPosting))
                            return;
                        _waitingLastFiles = false;
                        _error(tr("Error: the last files were never confirmed as posted, closing the Post"));
                        _keepInQueue = true;
                        _finishPosting();
                        if (!_postFinished)
                            emit noMoreConnection();
                    });
                }
                else
                {
                    _finishPosting();
                    if (!_postFinished)
                        emit noMoreConnection();
                }
            }
            else
            {
                // a backup server takes over (refused logins or lost connections)
                if (_switchToBackupServer())
                    return;

                // every connection was refused by the server because of the user / password:
                // waiting and retrying would loop for ever, so we stop here
                bool allRefused = !_closedConnections.isEmpty();
                for (NntpConnection *closed : _closedConnections)
                    allRefused = allRefused && closed->hasAuthFailed();
                if (allRefused)
                {
                    _error(tr("Authentication failed on all the connections: the server refused the user name or password. Post stopped."));
                    _finishPosting();
                    if (!_postFinished)
                        emit noMoreConnection();
                    return;
                }

                _error(tr("we lost all the connections..."));
                if (_ngPost->_tryResumePostWhenConnectionLost)
                {
                    int sleepDurationInSec = _ngPost->waitDurationBeforeAutoResume();
                    _logAs(NgPost::LOG_WARN, tr("Sleep for %1 sec before trying to reconnect").arg(sleepDurationInSec));
                    _ngPost->pause(false);
                    _resumeTimer.start(sleepDurationInSec*1000);
                }
                else
                {
                    _keepInQueue = true; // the network may be back at the next start
                    _finishPosting();
                    if (!_postFinished)
                        emit noMoreConnection();
                }
            }
        }
    }
}

void PostingJob::recoverArticle(NntpArticle *article, const NntpServerParams *server, const QString &conPrefix)
{
    QMutexLocker lock(&_secureRecovery); // called from the connection threads
    article->addRelease(server);
    article->resetNbTrySending();
    article->genNewId();

    // with 1 server: 3 connections can try it, with N servers: at least one connection of each server
    const int maxReleases = qMax(2, _nbEnabledServers);
    if (article->nbReleases() <= maxReleases)
    {
        _recoveryArticles.enqueue(article);
        if (_ngPost->debugMode())
            _logAs(NgPost::LOG_DEBUG, tr("[%1] Article given to another connection: %2").arg(conPrefix).arg(article->str()));
        return;
    }

    // it failed everywhere: keep it for the second round (if not too many)
    if (!_secondRoundDone && !_heldOverflow)
    {
        if (_heldArticles.size() < sMaxHeldArticles)
        {
            _heldArticles.append(article);
            if (_ngPost->debugMode())
                _logAs(NgPost::LOG_DEBUG, tr("[%1] Article kept for a second attempt: %2").arg(conPrefix).arg(article->str()));
            return;
        }
        _heldOverflow = true;
        _error(tr("More than %1 Articles failed: there won't be a second attempt, they are counted as failed").arg(
                   sMaxHeldArticles));
        for (NntpArticle *held : _heldArticles)
            emit held->failed(held->size());
        _heldArticles.clear();
    }
    _error(tr("give up on Article: %1").arg(article->str()));
    emit article->failed(article->size());
}

NntpArticle *PostingJob::takeRecoveryArticle(const NntpServerParams *server, bool onlyIfNotFailedThere)
{
    QMutexLocker lock(&_secureRecovery); // called from the connection threads
    for (int i = 0 ; i < _recoveryArticles.size() ; ++i)
    {
        NntpArticle *article = _recoveryArticles.at(i);
        // never on a server where it failed while another server could still take it
        bool canTake = !article->hasFailedOn(server)
                || (!onlyIfNotFailedThere && article->nbFailedServers() >= _nbEnabledServers);
        if (canTake)
        {
            _recoveryArticles.removeAt(i);
            return article;
        }
    }
    return nullptr;
}

void PostingJob::addToRecovery(const QQueue<NntpArticle*> &articles)
{
    QMutexLocker lock(&_secureRecovery);
    for (NntpArticle *article : articles)
        _recoveryArticles.enqueue(article);
}

bool PostingJob::_startSecondRoundIfNeeded()
{
    int nbArticles = 0;
    {
        QMutexLocker lock(&_secureRecovery);
        if (_recoveryArticles.isEmpty() && _heldArticles.isEmpty())
            return false;

        if (_secondRoundDone || _heldOverflow)
        {
            lock.unlock();
            _failRecoveryArticles();
            return false;
        }

        _secondRoundDone = true;
        for (NntpArticle *held : _heldArticles)
            _recoveryArticles.enqueue(held);
        _heldArticles.clear();
        for (NntpArticle *article : _recoveryArticles)
        {
            article->resetReleases(); // the servers where it failed are remembered: the others go first
            article->resetNbTrySending();
            article->genNewId();
        }
        nbArticles = _recoveryArticles.size();
    }

    int delayMs = secondRoundDelayMs();
    _logAs(NgPost::LOG_WARN, tr("%1 Article(s) could not be posted: new attempt in %2 seconds").arg(nbArticles).arg(delayMs / 1000));
    QTimer::singleShot(delayMs, this, [this]() { _restartConnectionsForSecondRound(); });
    return true;
}

void PostingJob::_restartConnectionsForSecondRound()
{
    if (MB_LoadAtomic(_stopPosting) || _postFinished)
        return;

    _logAs(NgPost::LOG_WARN, tr("Second attempt for the Articles that could not be posted"));
    _nntpConnections.append(_closedConnections);
    _closedConnections.clear();
    if (_isPaused)
        return; // they will be started by the resume

    for (NntpConnection *con : _nntpConnections)
    {
        con->resetErrorCount();
        emit con->startConnection();
    }
}

void PostingJob::_failRecoveryArticles()
{
    QMutexLocker lock(&_secureRecovery);
    for (NntpArticle *article : _recoveryArticles)
    {
        _error(tr("give up on Article: %1").arg(article->str()));
        emit article->failed(article->size());
    }
    _recoveryArticles.clear();
    for (NntpArticle *article : _heldArticles)
    {
        _error(tr("give up on Article: %1").arg(article->str()));
        emit article->failed(article->size());
    }
    _heldArticles.clear();
}

void PostingJob::onNntpFileStartPosting()
{
    NntpFile *nntpFile = static_cast<NntpFile*>(sender());
    if (!_ngPost->useHMI())
        _log(QString("[%1][%2: %3] >>>>> %4").arg(timestamp()).arg(tr("avg. speed")).arg(avgSpeed()).arg(nntpFile->name()));
}

void PostingJob::onNntpFilePosted()
{
    NntpFile *nntpFile = static_cast<NntpFile*>(sender());
    if (MB_LoadAtomic(_stopPosting))
    {
        // the Post is already closed (stopped, or all the connections were lost): the nzb is closed,
        // _finishPosting has listed this file as not posted. Nothing to write, just free it.
        _filesInProgress.remove(nntpFile);
        _liveFiles.remove(nntpFile->path());
        emit nntpFile->scheduleDeletion();
        return;
    }
    if (nntpFile->isRepost())
    {
        for (const RepostPart &repostPart : nntpFile->repostParts())
            _totalSize += static_cast<quint64>(repostPart.bytes);
    }
    else
        _totalSize += static_cast<quint64>(nntpFile->fileSize());
    ++_nbPosted;
    if (!_isRepost)
        emit filePosted(nntpFile->path(), nntpFile->nbArticles(), nntpFile->nbFailedArticles());

    if (_ngPost->_dispFilesPosting && !_ngPost->useHMI())
        _log(QString("[%1][%2: %3] <<<<< %4").arg(timestamp()).arg(tr("avg. speed")).arg(avgSpeed()).arg(nntpFile->name()));

    if (_isRepost)
        _collectRepostIds(nntpFile);
    else
    {
        if (_nzb && _nzb->isOpen())
            nntpFile->writeToNZB(_nzbStream, QString::fromStdString(_from));
        else
            _error(tr("Error: the nzb is already closed, %1 is not in it").arg(nntpFile->name()));

        // keep what we need to post again its failed Articles (the Articles are deleted with the file)
        RepostFile repostFile;
        if (nntpFile->collectRepost(repostFile))
            _repostInfo.files.append(repostFile);
        // what is on the server, to continue after a stop (the NntpFile is deleted now)
        QHash<uint, QString> ids;
        nntpFile->postedMsgIds(ids);
        _progressDone.insert(nntpFile->path(), ids);
        // and every posted Article, to verify them at the end
        if (_ngPost->_verifyPosts)
        {
            RepostFile posted;
            if (nntpFile->collectPosted(posted))
                _verifyFiles.append(posted);
        }
    }
    _filesInProgress.remove(nntpFile);
    _liveFiles.remove(nntpFile->path());
    emit nntpFile->scheduleDeletion();
    if (_nbPosted == _nbFiles)
    {
        _waitingLastFiles = false;
#ifdef __DEBUG__
        _log(QString("All files have been posted => closing Job (nb article uploaded: %1, failed: %2)").arg(
                 _nbArticlesUploaded).arg(_nbArticlesFailed));
#endif

        _postFinished = true;
        _finishPosting();

        if (!_verifying) // else postingFinished comes at the end of the verification
            emit postingFinished();
    }
}

void PostingJob::onNntpErrorReading()
{
    NntpFile *nntpFile = static_cast<NntpFile*>(sender());
    ++_nbPosted;
    emit filePosted(nntpFile->path(), nntpFile->nbArticles(), nntpFile->nbArticles());

    if (_ngPost->_dispFilesPosting && !_ngPost->useHMI())
        _log(tr("[avg. speed: %1] <<<<< %2").arg(avgSpeed()).arg(nntpFile->name()));

    _filesInProgress.remove(nntpFile);
    _filesFailed.insert(nntpFile);
    if (_nbPosted == _nbFiles)
    {
#ifdef __DEBUG__
        _log(QString("All files have been posted => closing Job (nb article uploaded: %1, failed: %2)").arg(
                 _nbArticlesUploaded).arg(_nbArticlesFailed));
#endif

        _postFinished = true;
        _finishPosting();

        if (!_verifying) // else postingFinished comes at the end of the verification
            emit postingFinished();
    }
}

void PostingJob::_log(const QString &aMsg, bool newline) const
{
    emit _ngPost->log(aMsg, newline);
    if (_postId >= 0)
        _ngPost->postList()->appendLog(_postId, aMsg, PostEntry::LOG_INFO, newline);
}

void PostingJob::_logAs(int level, const QString &aMsg) const
{
    emit _ngPost->logLevel(aMsg, level);
    if (_postId >= 0)
        _ngPost->postList()->appendLog(_postId, aMsg, level);
}

void PostingJob::_error(const QString &error) const
{
    emit _ngPost->error(error);
    if (_postId >= 0)
        _ngPost->postList()->appendLog(_postId, error, PostEntry::LOG_ERROR);
}

double PostingJob::avgSpeedBytes() const
{
    if (!_timeStart.isValid())
        return 0.;
    double sec = _uploadMs() / 1000.;
    return sec > 0. ? static_cast<double>(_uploadedSize) / sec : 0.;
}

int PostingJob::_createNntpConnections()
{
    _nbConnections    = 0;
    _nbEnabledServers = 0;
    // the servers chosen for this post (profile), else the enabled ones
    QList<NntpServerParams*> servers;
    if (!_serverKeys.isEmpty())
    {
        for (NntpServerParams *srvParams : _ngPost->_nntpServers)
            if (_serverKeys.contains(NgPost::serverKey(*srvParams)))
                servers << srvParams;
        if (servers.isEmpty())
            _logAs(NgPost::LOG_WARN, tr("The servers chosen for this post are not in the list of servers anymore (%1): the enabled servers are used").arg(
                       _serverKeys.join(", ")));
        else
            _log(tr("Servers of this post: %1").arg(_serverKeys.join(", ")));
    }
    if (servers.isEmpty())
        for (NntpServerParams *srvParams : _ngPost->_nntpServers)
            if (srvParams->enabled && !srvParams->backup)
                servers << srvParams;
    // the backup servers wait: the post goes on them only if the connections to these servers are lost
    _backupServers.clear();
    _backupIdx = 0;
    for (NntpServerParams *srvParams : _ngPost->_nntpServers)
        if (srvParams->enabled && srvParams->backup && !servers.contains(srvParams))
            _backupServers << srvParams;
    if (servers.isEmpty() && !_backupServers.isEmpty())
        servers << _backupServers.at(_backupIdx++); // only backup servers: the first one is used

    for (NntpServerParams *srvParams : servers)
    {
        _nbConnections += srvParams->nbCons;
        ++_nbEnabledServers;
        if (!_serverHosts.contains(srvParams->host))
            _serverHosts << srvParams->host;
    }
    if (_nbEnabledServers == 0)
        _nbEnabledServers = 1;

    _usedServers = servers;
    _nntpConnections.reserve(_nbConnections);
    for (NntpServerParams *srvParams : servers)
        for (int k = 0 ; k < srvParams->nbCons ; ++k)
            _nntpConnections.append(_newConnection(*srvParams));

    if (_ngPost->useHMI())
        _log(tr("Number of available Nntp Connections: %1").arg(_nbConnections));
    else
        _log(QString("[%1] %2: %3").arg(timestamp()).arg(tr("Number of available Nntp Connections")).arg(_nbConnections));
    if (SpeedLimiter::limit() > 0)
        _log(tr("Upload speed limited to %1 MB/s (all the connections together)").arg(
                 QLocale().toString(SpeedLimiter::limit() / (1024. * 1024.), 'g', 4)));

    return _nbConnections;
}

NntpConnection *PostingJob::_newConnection(const NntpServerParams &srvParams)
{
    NntpConnection *nntpCon = new NntpConnection(_ngPost, ++_lastConIdx, srvParams);
    connect(nntpCon, &NntpConnection::log,   _ngPost, &NgPost::onLog, Qt::QueuedConnection);
    connect(nntpCon, &NntpConnection::error, _ngPost, &NgPost::onError, Qt::QueuedConnection);
    connect(nntpCon, &NntpConnection::errorConnecting, _ngPost, &NgPost::onErrorConnecting, Qt::QueuedConnection);
    connect(nntpCon, &NntpConnection::disconnected, this, &PostingJob::onDisconnectedConnection, Qt::QueuedConnection);
    return nntpCon;
}

bool PostingJob::_switchToBackupServer()
{
    if (_backupIdx >= _backupServers.size() || _posters.isEmpty() || _isPaused)
        return false;
    NntpServerParams *srv = _backupServers.at(_backupIdx++);
    _logAs(NgPost::LOG_WARN, tr("All the connections to the servers are lost: the post continues on the backup server %1 (%2 connections)")
           .arg(srv->host).arg(srv->nbCons));
    ++_nbEnabledServers;
    _usedServers << srv;
    if (!_serverHosts.contains(srv->host))
        _serverHosts << srv->host;
    // the connections that were lost stay closed: they are only tried again if every backup fails
    for (int k = 0; k < srv->nbCons; ++k)
    {
        NntpConnection *con = _newConnection(*srv);
        _nntpConnections.append(con);
        _posters.at(k % _posters.size())->addConnection(con); // starts it in the thread of the Poster
    }
    return true;
}

void PostingJob::_preparePostersArticles()
{
    if (_ngPost->debugFull())
        _logAs(NgPost::LOG_DEBUG, "PostingJob::_prepareArticles");

    for (int i = 0 ; i < _ngPost->sNbPreparedArticlePerConnection ; ++i)
    {
        if (MB_LoadAtomic(_noMoreFiles))
            break;
        for (Poster *poster : _posters)
        {
            if (!poster->prepareArticlesInAdvance())
                break;
        }
    }
}

void PostingJob::_delOriginalFiles()
{
    for (const QFileInfo &fi : _originalFiles)
    {
        QString path = fi.absoluteFilePath();
        if (!_movePostedTo.isEmpty())
        {
            PostedMover::Result res = PostedMover::move(fi, _movePostedTo);
            if (res.ok)
                _log(tr("Moved the posted %1 %2 to %3").arg(fi.isDir()?tr("folder"):tr("file")).arg(path).arg(res.target));
            else
                _logAs(NgPost::LOG_WARN, tr("Couldn't move the posted %1: %2").arg(path).arg(res.error));
            continue;
        }
        _log(tr("Deleting posted %1: %2").arg(fi.isDir()?tr("folder"):tr("file")).arg(path));
        if (fi.isDir())
        {
            QDir dir(path);
            dir.removeRecursively();
        }
        else
            QFile::remove(path);
    }
}



NntpArticle *PostingJob::_readNextArticleIntoBufferPtr(const QString &threadName, char **bufferPtr)
{
//qDebug() << "[PostingJob::readNextArticleIntoBufferPtr] " << threadName;
    if (!_nntpFile)
    {
        _nntpFile = _getNextFile();
        if (!_nntpFile)
        {
            _noMoreFiles = 0x1;
#ifdef __DEBUG__
            _logAs(NgPost::LOG_DEBUG, tr("[%1] No more file to post...").arg(threadName));
#endif
            return nullptr;
        }
    }

    if (!_file)
    {
        _file = new QFile(_nntpFile->path());
        if (_file->open(QIODevice::ReadOnly))
        {
            if (_ngPost->debugFull())
                _logAs(NgPost::LOG_DEBUG, tr("[%1] starting processing file %2").arg(threadName).arg(_nntpFile->path()));
            _part = 0;
        }
        else
        {
            if (_ngPost->debugMode())
                _error(tr("[%1] Error: couldn't open file %2").arg(threadName).arg(_nntpFile->path()));
            else
                _error(tr("Error: couldn't open file %1").arg(_nntpFile->path()));
            emit _nntpFile->errorReadingFile();
            delete _file;
            _file = nullptr;
            _nntpFile = nullptr;
            return _readNextArticleIntoBufferPtr(threadName, bufferPtr); // Check if we have more files
        }
    }


    if (_file && _nntpFile->usesPartList())
    {
        // posting again only the Articles that failed, or the ones not posted before a stop: we read exactly their part of the file
        const QVector<RepostPart> &parts = _nntpFile->repostParts();
        if (static_cast<int>(_part) < parts.size())
        {
            const RepostPart &repostPart = parts.at(static_cast<int>(_part++));
            qint64 bytesRead = 0;
            if (repostPart.bytes > 0 && repostPart.bytes <= static_cast<qint64>(_ngPost->articleSize())
                    && _file->seek(repostPart.pos))
                bytesRead = _file->read(*bufferPtr, repostPart.bytes);
            if (bytesRead != repostPart.bytes)
            {
                _error(tr("Error: couldn't read the Article %1 of %2 (has the file been modified or the Article size changed?)").arg(
                           repostPart.part).arg(_nntpFile->path()));
                emit _nntpFile->errorReadingFile();
                _file->close();
                delete _file;
                _file = nullptr;
                _nntpFile = nullptr;
                return _readNextArticleIntoBufferPtr(threadName, bufferPtr);
            }
            (*bufferPtr)[bytesRead] = '\0';
            return new NntpArticle(_nntpFile, repostPart.part, repostPart.pos, bytesRead,
                                   _obfuscateArticles ? nullptr : &_from, _obfuscateArticles);
        }
        _file->close();
        delete _file;
        _file = nullptr;
        _nntpFile = nullptr;
        return _readNextArticleIntoBufferPtr(threadName, bufferPtr); // all the Articles of this file are read
    }

    if (_file)
    {
        qint64 pos       = _file->pos();
        qint64 bytesRead = _file->read(*bufferPtr, _ngPost->articleSize());
        if (bytesRead > 0)
        {
            (*bufferPtr)[bytesRead] = '\0';
            if (_ngPost->debugFull())
                _logAs(NgPost::LOG_DEBUG, tr("[%1] we've read %2 bytes from %3 (=> new pos: %4)").arg(threadName).arg(bytesRead).arg(pos).arg(_file->pos()));
            ++_part;
            NntpArticle *article = new NntpArticle(_nntpFile, _part, pos, bytesRead,
                                                   _obfuscateArticles ? nullptr : &_from,
                                                   _obfuscateArticles);
            return article;
        }
        else
        {
            if (_ngPost->debugFull())
                _logAs(NgPost::LOG_DEBUG, tr("[%1] finished processing file %2").arg(threadName).arg(_nntpFile->path()));

            _file->close();
            delete _file;
            _file = nullptr;
            _nntpFile = nullptr;
        }
    }

    return _readNextArticleIntoBufferPtr(threadName, bufferPtr); // if we didn't have an Article, check next file
}


void PostingJob::_initPosting()
{
    // initialize buffer and nzb file
    if (!_overwriteNzb && !_isRepost)
    {
        QFileInfo fi(_nzbFilePath);
        if (fi.exists())
        {
            QString baseName     = fi.completeBaseName();
            ushort  nbDuplicates = 1;
            do {
                _nzbFilePath = QString("%1/%2_%3.nzb").arg(fi.absolutePath()).arg(baseName).arg(nbDuplicates++);
                fi = QFileInfo(_nzbFilePath);
            } while(fi.exists());

            _nzbFilePath = fi.absoluteFilePath();
        }
    }
    _nzb     = _isRepost ? nullptr : new QFile(_nzbFilePath);
    _nbFiles = static_cast<uint>(_files.size());

    int numPadding = 1;
    double padding = static_cast<double>(_nbFiles) / 10.;
    while (padding > 1.)
    {
        ++numPadding;
        padding /= 10.;
    }

    if (_isRepost)
    {
        // only the Articles that failed: same numbers, groups and total of Articles as the first time
        _filesToUpload.reserve(static_cast<int>(_nbFiles));
        for (const RepostFile &repostFile : _repostSource.files)
        {
            NntpFile *nntpFile = new NntpFile(this, QFileInfo(repostFile.path),
                                              repostFile.num, repostFile.nbFiles, repostFile.padding,
                                              repostFile.groups,
                                              repostFile.nbArticles, static_cast<uint>(repostFile.parts.size()));
            nntpFile->setRepostParts(repostFile.parts);
            connect(nntpFile, &NntpFile::allArticlesArePosted, this, &PostingJob::onNntpFilePosted, Qt::QueuedConnection);
            connect(nntpFile, &NntpFile::errorReadingFile,     this, &PostingJob::onNntpErrorReading, Qt::QueuedConnection);
            _filesToUpload.enqueue(nntpFile);
            _nbArticlesTotal += nntpFile->nbExpectedArticles();
            for (const RepostPart &part : repostFile.parts)
                _plannedSize += static_cast<quint64>(part.bytes);
        }
        emit articlesNumber(_nbArticlesTotal);
        return;
    }

    // initialize the NntpFiles (active objects)
    _filesToUpload.reserve(static_cast<int>(_nbFiles));
    uint fileNum = 0;
    int nbGroups = _grpList.size();
    for (const QFileInfo &file : _files)
    {
        // a continued post keeps the groups of each file (they can be chosen at random)
        QList<QString> groups = _continued ? _resumeFiles.at(static_cast<int>(fileNum)).groups :
                                (_obfuscateArticles && _ngPost->groupPolicyPerFile() && nbGroups > 1 ?
                                     QStringList(_grpList.at(std::rand() % nbGroups)) : _grpList);
        NntpFile *nntpFile = new NntpFile(this,
                                          file,
                                          ++fileNum,
                                          _nbFiles,
                                          numPadding,
                                          groups);
        if (_continued)
            nntpFile->setResumed(_resumeFiles.at(static_cast<int>(fileNum) - 1).posted, NgPost::articleSize());
        ProgressFile pf;
        pf.path    = file.absoluteFilePath();
        pf.size    = file.size();
        pf.mtimeMs = QFileInfo(pf.path).lastModified().toMSecsSinceEpoch();
        pf.groups  = groups;
        _progressFiles << pf;
        _liveFiles.insert(pf.path, nntpFile);
        connect(nntpFile, &NntpFile::allArticlesArePosted, this, &PostingJob::onNntpFilePosted, Qt::QueuedConnection);
        connect(nntpFile, &NntpFile::errorReadingFile,     this, &PostingJob::onNntpErrorReading, Qt::QueuedConnection);
        if (_ngPost->_dispFilesPosting && _ngPost->debugMode())
            connect(nntpFile, &NntpFile::startPosting, this, &PostingJob::onNntpFileStartPosting, Qt::QueuedConnection);

        _filesToUpload.enqueue(nntpFile);
        _nbArticlesTotal += nntpFile->nbExpectedArticles();
        if (nntpFile->isResumed())
            for (const RepostPart &part : nntpFile->repostParts())
                _plannedSize += static_cast<quint64>(part.bytes);
        else
            _plannedSize += static_cast<quint64>(nntpFile->fileSize());
    }
    emit articlesNumber(_nbArticlesTotal);
}

void PostingJob::_readMediaInfo()
{
    if (!_ngPost->_genNfo || !_ngPost->_nfoMedia || _nfoHidesNames() || _isRepost)
        return;
    QString program = MediaInfoReader::findProgram(_ngPost->_mediaInfoPath);
    if (program.isEmpty())
    {
        _log(tr("MediaInfo was not found: the NFO file has no media information"));
        return;
    }
    QList<QPair<QString, QString>> files;
    for (const QFileInfo &fi : _inputFiles)
    {
        if (fi.isDir())
        {
            QDir base(fi.absoluteFilePath());
            QDirIterator it(base.absolutePath(), QDir::Files|QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
            QList<QPair<QString, QString>> found;
            while (it.hasNext())
            {
                it.next();
                found.append({fi.fileName() + "/" + base.relativeFilePath(it.filePath()), it.filePath()});
            }
            std::sort(found.begin(), found.end());
            files += found;
        }
        else
            files.append({fi.fileName(), fi.absoluteFilePath()});
    }
    MediaInfoReader::Result res = MediaInfoReader::read(program, files);
    _nfoMedia          = res.entries;
    _nfoMediaFiles     = res.nbMediaFiles;
    _nfoMediaDescribed = res.nbDescribed;
    _nfoMediaTimedOut  = res.timedOut;
}

void PostingJob::_warnLowSpace()
{
    // the checks before a post (Quick Post, Guided Post, Auto Posting) look at the space when the post is made by hand, but a file that
    // arrives in a watched folder, or a post of the command line, has no one to ask: the warning is in the log of the post
    if (_isRepost || (!_doCompress && !_doPar2) || _tmpPath.isEmpty())
        return;
    qint64 bytes = 0;
    int nbFiles = 0;
    PostPreview::measure(_files, bytes, nbFiles);
    PostPreview::Input in;
    in.sourceBytes = bytes;
    in.compress    = _doCompress;
    in.par2        = _doPar2;
    in.par2Pct     = _par2Pct;
    QStorageInfo storage(QFileInfo(_tmpPath).exists() ? _tmpPath : QDir::tempPath());
    in.freeBytesTmp = storage.isValid() ? storage.bytesAvailable() : -1;
    const PostPreview::Result r = PostPreview::compute(in);
    if (r.lowSpace)
        _error(tr("Warning: the temporary folder may not have enough free space: about %1 needed, %2 free (%3). The post may fail.")
               .arg(humanSize(static_cast<double>(r.tmpNeeded)), humanSize(static_cast<double>(r.tmpFree)),
                    QDir::toNativeSeparators(_tmpPath)));
}

QTemporaryDir *PostingJob::_extraDir()
{
    if (!_nfoDir)
    {
        _nfoDir = new QTemporaryDir();
        _nfoDir->setAutoRemove(false); // kept if the post stops and stays in the queue (to continue it)
    }
    if (!_nfoDir->isValid())
        return nullptr;
    return _nfoDir;
}

void PostingJob::_startSfv()
{
    // the files of the post, without the par2 files (they repair, they are not part of what is checked)
    _sfvPaths.clear();
    for (const QFileInfo &fi : _files)
        if (fi.isFile() && !fi.fileName().endsWith(".par2", Qt::CaseInsensitive))
            _sfvPaths << fi.absoluteFilePath();
    _sfvEntries.clear();
    _sfvCancel = false;
    _log(tr("Computing the CRC32 of %n file(s) for the SFV check file...", "", _sfvPaths.size()));
    _sfvThread = QThread::create([this](){
        for (const QString &path : _sfvPaths)
        {
            SfvFile::Entry e;
            e.name = QFileInfo(path).fileName();
            if (!SfvFile::fileCrc(path, e.crc, &_sfvCancel))
            {
                e.name.clear(); // read error (or stopped): the file is not in the SFV
                if (_sfvCancel.load())
                    return;
            }
            _sfvEntries.append(e);
        }
    });
    connect(_sfvThread, &QThread::finished, this, &PostingJob::_onSfvDone, Qt::QueuedConnection);
    _sfvThread->start();
}

void PostingJob::_onSfvDone()
{
    if (!_sfvThread)
        return;
    _sfvThread->wait();
    delete _sfvThread;
    _sfvThread = nullptr;
    if (_sfvCancel.load())
        return; // the post was stopped
    _writeSfv();
    _postFilesGo();
}

void PostingJob::_stopSfv()
{
    if (!_sfvThread)
        return;
    _sfvCancel = true;
    _sfvThread->wait();
    delete _sfvThread;
    _sfvThread = nullptr;
}

void PostingJob::_writeSfv()
{
    QList<SfvFile::Entry> entries;
    for (const SfvFile::Entry &e : _sfvEntries)
        if (!e.name.isEmpty())
            entries.append(e);
    const int nbErrors = _sfvEntries.size() - entries.size();
    if (nbErrors)
        _error(tr("Error: %n file(s) couldn't be read for the SFV check file: they are not in it", "", nbErrors));
    if (entries.isEmpty())
        return;
    _sfvContent = SfvFile::build(entries, QString("%1 %2").arg(_ngPost->appName(), NgPost::versionLabel()), QDateTime::currentDateTime());
    _log(tr("SFV check file ready: %n file(s)", "", entries.size()));

    // posted with the files, except when the names are hidden (it would show them)
    if (_obfuscateFileName || _obfuscateArticles)
    {
        _log(tr("The SFV check file is not posted with the files (their names are hidden), it is only written next to the nzb"));
        return;
    }
    if (!_extraDir())
    {
        _error(tr("Couldn't create a temporary folder for the SFV file: it is not posted"));
        return;
    }
    QFile sfv(_nfoDir->filePath(QFileInfo(_nzbFilePath).completeBaseName() + ".sfv"));
    if (sfv.open(QIODevice::WriteOnly) && sfv.write(_sfvContent) >= 0)
    {
        sfv.close();
        _files << QFileInfo(sfv.fileName());
    }
    else
        _error(tr("Couldn't write the SFV file: it is not posted"));
}

void PostingJob::_saveSfvNextToNzb()
{
    if (_sfvContent.isEmpty())
        return;
    QFileInfo nzb(_nzbFilePath);
    QSaveFile file(QString("%1/%2.sfv").arg(nzb.absolutePath(), nzb.completeBaseName()));
    if (file.open(QIODevice::WriteOnly) && file.write(_sfvContent) >= 0 && file.commit())
        _log(tr("SFV file written: %1").arg(QDir::toNativeSeparators(QFileInfo(file.fileName()).absoluteFilePath())));
    else
        _error(tr("Couldn't write the SFV file next to the nzb: %1").arg(QDir::toNativeSeparators(file.fileName())));
}

void PostingJob::_prepareNfo()
{
    NfoWriter::NfoInfo info;
    info.postName   = QFileInfo(_nzbFilePath).completeBaseName();
    info.appName    = _ngPost->appName();
    info.appVersion = NgPost::versionLabel();
    info.date       = QDateTime::currentDateTime();
    for (const QFileInfo &fi : _inputFiles)
    {
        if (fi.isDir())
        {
            QDir base(fi.absoluteFilePath());
            QDirIterator it(base.absolutePath(), QDir::Files|QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
            QList<NfoWriter::File> found;
            while (it.hasNext())
            {
                it.next();
                found.append({fi.fileName() + "/" + base.relativeFilePath(it.filePath()), it.fileInfo().size()});
            }
            std::sort(found.begin(), found.end(), [](const NfoWriter::File &a, const NfoWriter::File &b){ return a.name < b.name; });
            info.files += found;
        }
        else
            info.files.append({fi.fileName(), fi.size()});
    }
    // the names of the files must not appear in a post that hides them
    info.hideNames  = _nfoHidesNames();
    info.compressed = _doCompress;
    info.archiveFormat = _use7z ? "7z" : "RAR";
    info.par2       = _doPar2;
    info.par2Pct    = _par2Pct;
    for (const QFileInfo &fi : _files)
    {
        info.uploadedSize += fi.size();
        if (_doCompress && !fi.fileName().endsWith(".par2", Qt::CaseInsensitive))
            ++info.nbVolumes;
    }
    if (_ngPost->_nfoPassword)
        info.password = _rarPass;
    info.freeText = _ngPost->_nfoText;
    info.style          = NfoWriter::styleFromKey(_ngPost->_nfoStyle);
    info.ascii          = _ngPost->_nfoAscii;
    info.banner         = _ngPost->_nfoBanner;
    info.credit         = _ngPost->_nfoCredit;
    info.mediaEnabled   = _ngPost->_nfoMedia;
    info.media          = _nfoMedia;
    info.mediaFiles     = _nfoMediaFiles;
    info.mediaDescribed = _nfoMediaDescribed;
    info.mediaTimedOut  = _nfoMediaTimedOut;
    _nfoContent   = NfoWriter::build(info);

    if (!_ngPost->_nfoInPost)
        return;
    if (!_extraDir())
    {
        _error(tr("Couldn't create a temporary folder for the NFO file: it is not posted"));
        return;
    }
    // with obfuscated file names the NFO gets a random name too
    QString name = _obfuscateFileName ? _ngPost->randomPass(_ngPost->_lengthName) : info.postName;
    QFile nfo(_nfoDir->filePath(name + ".nfo"));
    if (nfo.open(QIODevice::WriteOnly))
    {
        nfo.write(NfoWriter::encode(_nfoContent));
        nfo.close();
        _files << QFileInfo(nfo.fileName());
    }
    else
        _error(tr("Couldn't write the NFO file: it is not posted"));
}

bool PostingJob::_nfoHidesNames() const
{
    return _ngPost->_nfoInPost && (_obfuscateFileName || _obfuscateArticles);
}

void PostingJob::_saveNfoNextToNzb()
{
    if (_nfoContent.isEmpty())
        return;
    QFileInfo nzb(_nzbFilePath);
    QSaveFile file(QString("%1/%2.nfo").arg(nzb.absolutePath(), nzb.completeBaseName()));
    if (file.open(QIODevice::WriteOnly) && file.write(NfoWriter::encode(_nfoContent)) >= 0 && file.commit())
        _log(tr("NFO file written: %1").arg(QDir::toNativeSeparators(QFileInfo(file.fileName()).absoluteFilePath())));
    else
        _error(tr("Couldn't write the NFO file next to the nzb: %1").arg(QDir::toNativeSeparators(file.fileName())));
}

void PostingJob::_finishPosting()
{
#ifdef __DEBUG__
qDebug() << "[MB_TRACE][PostingJob::_finishPosting]";
#endif
    _progressTimer.stop();
    // stopped before the end (closed, connections lost...): the queue keeps what is on the server
    if (_postStarted && !_postFinished && !_isRepost)
        _ngPost->queueSaveJob(this);
    _stopPosting = 0x1;

    if (_timeStart.isValid() && _postFinished)
    {
        _nbArticlesUploaded = _nbArticlesTotal; // we might not have processed the last onArticlePosted
        _uploadedSize       = _totalSize;
    }

    if (_ngPost->debugMode())
        _logAs(NgPost::LOG_DEBUG, "Finishing posting...");

    _phase = Phase::DONE;
    _ngPost->_finishPosting(); // to update progress bar

    // 1.: print stats
    if (_timeStart.isValid())
    {
        _printStats();
        _uploadEndMs = _timeStart.elapsed() - _pauseDuration;
    }


    for (NntpConnection *con : _nntpConnections)
        emit con->killConnection();

    qApp->processEvents();


    // 4.: stop and wait for all threads
    // 2.: close nzb file
    _closeNzb();
    _fillRepostMeta();


    // 3.: close all the connections (they're living in the _threadPool)
    for (Poster *poster : _posters)
        poster->stopThreads();

    if (_ngPost->debugMode())
        _logAs(NgPost::LOG_DEBUG, "All posters stopped...");


#ifdef __DEBUG__
    _logAs(NgPost::LOG_DEBUG, "All connections are closed...");
#endif

    // 5.: print out the list of files that havn't been posted
    // (in case of disconnection)
    int nbPendingFiles = _filesToUpload.size() + _filesInProgress.size() + _filesFailed.size();
    if (nbPendingFiles)
    {
        _error(tr("ERROR: there were %1 on %2 that havn't been posted:").arg(
                   nbPendingFiles).arg(_nbFiles));
        bool isDebugMode = _ngPost->debugMode();
        for (NntpFile *file : _filesInProgress)
        {
            QString msg = QString("  - %1").arg(file->stats());
            if (isDebugMode)
                msg += QString(" (fInProgress%1)").arg(file->missingArticles());
            _error(msg);
        }
        for (NntpFile *file : _filesToUpload)
        {
            QString msg = QString("  - %1").arg(file->stats());
            if (isDebugMode)
                msg += QString(" (fToUpload%1)").arg(file->missingArticles());
            _error(msg);
        }
        for (NntpFile *file : _filesFailed)
        {
            QString msg = QString("  - %1").arg(file->stats());
            if (isDebugMode)
                msg += QString(" (fFailed%1)").arg(file->missingArticles());
            _error(msg);
        }
        _error(tr("you can try to repost only those and concatenate the nzb with the current one ;)"));
    }

    // the Articles are verified before the files are deleted or moved (the history line is written when it starts)
    if (_startVerification())
        return; // _onVerified continues

    _finishPostingEnd();
}

void PostingJob::_finishPostingEnd()
{
    // (files not posted at all were listed by _finishPosting: nothing is deleted then)
    int nbPendingFiles = _filesToUpload.size() + _filesInProgress.size() + _filesFailed.size();
    if (!nbPendingFiles && _postFinished && MB_LoadAtomic(_delFilesAfterPost) && !_isRepost)
    {
        if (_nbArticlesFailed == 0 && _repostInfo.isEmpty())
            _delOriginalFiles();
        else if (_nbArticlesFailed == 0 && _verifyNbMissing)
            _logAs(NgPost::LOG_WARN, _movePostedTo.isEmpty()
                   ? tr("The original files have NOT been deleted because some Articles are missing on the server.")
                   : tr("The original files have NOT been moved because some Articles are missing on the server."));
        else
            _logAs(NgPost::LOG_WARN, _movePostedTo.isEmpty()
                   ? tr("The original files have NOT been deleted because some Articles couldn't be posted.")
                   : tr("The original files have NOT been moved because some Articles couldn't be posted."));
    }

    if (_isRepost)
        _applyRepost();

    _ngPost->queueJobEnded(this);
}

QList<NntpServerParams*> PostingJob::verifyServers() const
{
    QList<NntpServerParams*> marked, ofPost;
    for (NntpServerParams *srv : _ngPost->_nntpServers)
    {
        if (srv->nzbCheck) // even if it is disabled: a server can be used only to check
            marked << srv;
        if (_serverKeys.isEmpty() ? (srv->enabled && !srv->backup) : _serverKeys.contains(NgPost::serverKey(*srv)))
            ofPost << srv;
    }
    if (!marked.isEmpty())
        return marked;
    return _usedServers.isEmpty() ? ofPost : _usedServers; // the servers that really got the Articles
}

int PostingJob::verifyDone() const { return _verifier ? _verifier->nbDone() : 0; }
int PostingJob::verifyTotal() const { return _verifier ? _verifier->nbToDo() : 0; }
bool PostingJob::verifyWaiting() const { return _verifier && _verifier->isWaiting(); }

bool PostingJob::_startVerification()
{
    if (!_ngPost->_verifyPosts || !_postFinished || _verifying || _verifier)
        return false;
    QStringList ids;
    if (_isRepost)
    {
        for (const QPair<QString, QString> &id : _repostIds)
            ids << id.second;
    }
    else
    {
        for (const RepostFile &file : _verifyFiles)
            for (const RepostPart &part : file.parts)
                ids << part.oldMsgId;
    }
    if (ids.isEmpty())
        return false;

    _verifier = new ArticleChecker(this);
    _verifier->setServers(verifyServers());
    _verifier->setDebug(_ngPost->debugMode());
    _verifier->setTries(_ngPost->_verifyTries, _ngPost->_verifyWait * 1000);
    if (!_verifier->hasServers())
    {
        _verifyResult = QString("NOT CHECKED (%1/%1)").arg(ids.size());
        _logAs(NgPost::LOG_WARN, tr("The Articles are not verified: no server can be used to check them"));
        return false;
    }
    connect(_verifier, &ArticleChecker::logMessage, this, [this](const QString &msg) { _logAs(NgPost::LOG_WARN, msg); });
    connect(_verifier, &ArticleChecker::waiting, this, [this](int sec) {
        if (sec > 0)
            _log(tr("Verification: waiting %1 s so that the Articles reach the server...").arg(sec));
    });
    connect(_verifier, &ArticleChecker::finished, this, &PostingJob::_onVerified, Qt::QueuedConnection);
    _verifying = true;
    _phase     = Phase::VERIFYING;
    // closed during the verification: the post is not started again at the next start, and it is in the history
    _ngPost->queueJobUploaded(this);
    _ngPost->writeHistoryLine(this, QString("NOT CHECKED (%1/%1)").arg(ids.size()));
    _logAs(NgPost::LOG_PHASE, tr("Verification of %1 Articles on %2").arg(ids.size()).arg(_verifier->serverNames()));
    _verifier->start(ids);
    _ngPost->verificationStarted(this);
    return true;
}

void PostingJob::_onVerified()
{
    const ArticleChecker::Result &res = _verifier->result();
    const int total = res.total;
    if (res.missing.isEmpty() && res.unchecked.isEmpty() && !res.aborted)
    {
        _verifyResult = "OK";
        _logAs(NgPost::LOG_OK, tr("Verification done: the %1 Articles are on the server").arg(total));
    }
    else if (!res.missing.isEmpty())
    {
        _verifyResult = QString("MISSING (%1/%2)").arg(res.missing.size()).arg(total);
        _error(tr("Verification: %1 Article(s) on %2 are missing on the server").arg(res.missing.size()).arg(total));
    }
    else
    {
        _verifyResult = QString("NOT CHECKED (%1/%2)").arg(res.unchecked.size()).arg(total);
        _logAs(NgPost::LOG_WARN, res.aborted ? tr("Verification stopped: %1 Article(s) on %2 not checked").arg(res.unchecked.size()).arg(total)
                                             : tr("Verification: %1 Article(s) on %2 could not be checked").arg(res.unchecked.size()).arg(total));
    }
    if (!res.missing.isEmpty() && !res.unchecked.isEmpty())
        _logAs(NgPost::LOG_WARN, tr("Verification: %1 more Article(s) could not be checked").arg(res.unchecked.size()));

    QSet<QString> missing;
    for (const QString &id : res.missing)
        missing.insert(id);
    _verifyNbMissing = missing.size();
    if (_isRepost)
    {   // an Article posted again that the server doesn't have: the nzb keeps the old one, it is still missing
        QVector<QPair<QString, QString>> kept;
        for (const QPair<QString, QString> &id : _repostIds)
            if (!missing.contains(id.second))
                kept << id;
        _repostIds = kept;
    }
    else if (!missing.isEmpty())
    {   // the missing Articles join the failed ones: they can be posted again (button, queue, or automatically)
        for (const RepostFile &posted : _verifyFiles)
        {
            QVector<RepostPart> parts;
            for (const RepostPart &part : posted.parts)
                if (missing.contains(part.oldMsgId))
                    parts << part;
            if (parts.isEmpty())
                continue;
            bool merged = false;
            for (RepostFile &failed : _repostInfo.files)
            {
                if (failed.path == posted.path)
                {
                    failed.parts += parts;
                    std::sort(failed.parts.begin(), failed.parts.end(),
                              [](const RepostPart &a, const RepostPart &b){ return a.part < b.part; });
                    merged = true;
                    break;
                }
            }
            if (!merged)
            {
                RepostFile file = posted;
                file.parts = parts;
                _repostInfo.files.append(file);
            }
        }
        _fillRepostMeta();
    }
    _verifyFiles.clear();
    _verifying = false;
    _phase     = Phase::DONE;
    _finishPostingEnd();
    emit postingFinished();
}

PostingJob *PostingJob::createRepostJob(NgPost *ngPost, const RepostInfo &info, PostingWidget *postWidget)
{
    QFileInfoList files;
    for (const RepostFile &file : info.files)
        files << QFileInfo(file.path);

    PostingJob *job = new PostingJob(ngPost, info.nzbPath, files, postWidget,
                                     info.grpList, info.from,
                                     info.obfuscateArticles, false,
                                     QString(), QString(), QString(), 0, false, 0,
                                     false, false, QString(), QString(),
                                     info.keepRar, false, true);
    job->_isRepost       = true;
    job->_queueId        = info.queueId;
    job->_repostSource   = info;
    job->_originalFiles  = info.originals;
    job->_delFilesAfterPost = info.delOriginals ? 0x1 : 0x0;
    job->_movePostedTo      = info.movePostedTo;
    job->_packed         = true; // the archives already exist
    return job;
}

static QJsonArray sToJsonArray(const QList<QString> &list)
{
    QJsonArray arr;
    for (const QString &str : list)
        arr << str;
    return arr;
}

QJsonObject PostingJob::toQueueEntry() const
{
    QJsonObject entry;
    entry.insert("id", _queueId);
    entry.insert("state", PostQueue::sStateWaiting);
    entry.insert("added", QDateTime::currentDateTime().toString(Qt::ISODate));
    QList<QString> files;
    for (const QFileInfo &fi : _inputFiles)
        files << fi.absoluteFilePath();
    entry.insert("files", sToJsonArray(files));
    entry.insert("nzb", _nzbFilePath);
    entry.insert("nzbFinal", _nzbPathFinal);
    entry.insert("overwriteNzb", _overwriteNzb);
    entry.insert("groups", sToJsonArray(_grpList));
    if (!_serverKeys.isEmpty())
        entry.insert("servers", sToJsonArray(_serverKeys));
    entry.insert("from", QString::fromStdString(_from));
    entry.insert("obfuscateArticles", _obfuscateArticles);
    entry.insert("obfuscateFileName", _obfuscateFileName);
    entry.insert("tmpPath", _tmpPath);
    entry.insert("rarPath", _rarPath);
    entry.insert("rarArgs", _rarArgs);
    entry.insert("rarSize", static_cast<int>(_rarSize));
    entry.insert("useRarMax", _useRarMax);
    entry.insert("par2Pct", static_cast<int>(_par2Pct));
    entry.insert("compress", _doCompress);
    entry.insert("par2", _doPar2);
    entry.insert("rarName", _rarName);
    entry.insert("rarPass", _rarPass);
    entry.insert("keepRar", _keepRar);
    entry.insert("delFiles", MB_LoadAtomic(_delFilesAfterPost) ? true : false);
    entry.insert("priority", QueueOrder::priorityKey(_priority));
    entry.insert("paused", _held || _pauseRequested || (_isPaused && _pausedByUser));
    if (!_isRepost && !_progressFiles.isEmpty())
        entry.insert("progress", _progressJson());
    return entry;
}

int PostingJob::progressSaveMs()
{
    bool ok = false;
    int ms = qEnvironmentVariableIntValue("NGPOST_PROGRESS_SAVE_MS", &ok);
    return ok && ms > 0 ? ms : 30000;
}

QJsonObject PostingJob::_progressJson() const
{
    QJsonArray files;
    for (const ProgressFile &pf : _progressFiles)
    {
        QHash<uint, QString> ids = _progressDone.value(pf.path);
        if (NntpFile *live = _liveFiles.value(pf.path, nullptr))
            live->postedMsgIds(ids);
        QJsonObject posted;
        for (auto it = ids.cbegin(); it != ids.cend(); ++it)
            posted.insert(QString::number(it.key()), it.value());
        QJsonObject f;
        f.insert("path", pf.path);
        f.insert("size", static_cast<double>(pf.size));
        f.insert("mtime", static_cast<double>(pf.mtimeMs));
        f.insert("groups", sToJsonArray(pf.groups));
        f.insert("posted", posted);
        files << f;
    }
    QJsonObject progress;
    QList<QString> inputs;
    for (const QFileInfo &fi : _inputFiles)
        inputs << fi.absoluteFilePath();
    progress.insert("inputs", sToJsonArray(inputs)); // the progress belongs to these files only
    progress.insert("articleSize", static_cast<double>(NgPost::articleSize()));
    progress.insert("compressDir", _compressDir ? _compressDir->absolutePath() : _resumeCompressDir);
    progress.insert("files", files);
    return progress;
}

void PostingJob::_writeCompleteFiles()
{
    // files of a continued post that were completely posted before the stop: they go in the nzb at once
    QQueue<NntpFile*> left;
    while (!_filesToUpload.isEmpty())
    {
        NntpFile *nntpFile = _filesToUpload.dequeue();
        if (nntpFile->nbExpectedArticles() > 0)
        {
            left.enqueue(nntpFile);
            continue;
        }
        nntpFile->writeToNZB(_nzbStream, QString::fromStdString(_from));
        QHash<uint, QString> ids;
        nntpFile->postedMsgIds(ids);
        _progressDone.insert(nntpFile->path(), ids);
        if (_ngPost->_verifyPosts)
        {
            RepostFile posted;
            if (nntpFile->collectPosted(posted))
                _verifyFiles.append(posted);
        }
        _totalSize += static_cast<quint64>(nntpFile->fileSize());
        ++_nbPosted;
        emit filePosted(nntpFile->path(), nntpFile->nbArticles(), 0);
        _liveFiles.remove(nntpFile->path());
        emit nntpFile->scheduleDeletion();
    }
    _filesToUpload = left;
}

PostingJob *PostingJob::fromQueueEntry(NgPost *ngPost, const QJsonObject &entry, PostingWidget *postWidget, QString &error)
{
    QFileInfoList files;
    QStringList   missingFiles;
    for (const QJsonValue &val : entry.value("files").toArray())
    {
        QFileInfo fi(val.toString());
        if (fi.exists())
            files << fi;
        else
            missingFiles << val.toString();
    }
    if (!missingFiles.isEmpty() || files.isEmpty())
    {
        error = tr("the files to post are not there anymore: %1").arg(missingFiles.join(", "));
        return nullptr;
    }

    QList<QString> groups;
    for (const QJsonValue &val : entry.value("groups").toArray())
        groups << val.toString();

    bool nzbFinal = entry.value("nzbFinal").toBool();
    PostingJob *job = new PostingJob(ngPost, entry.value("nzb").toString(), files, postWidget,
                                     groups, entry.value("from").toString().toStdString(),
                                     entry.value("obfuscateArticles").toBool(), entry.value("obfuscateFileName").toBool(),
                                     entry.value("tmpPath").toString(), entry.value("rarPath").toString(),
                                     entry.value("rarArgs").toString(),
                                     static_cast<uint>(entry.value("rarSize").toInt()), entry.value("useRarMax").toBool(),
                                     static_cast<uint>(entry.value("par2Pct").toInt()),
                                     entry.value("compress").toBool(), entry.value("par2").toBool(),
                                     entry.value("rarName").toString(), entry.value("rarPass").toString(),
                                     entry.value("keepRar").toBool(), entry.value("delFiles").toBool(),
                                     // the nzb of the interrupted post is ours: overwrite it
                                     nzbFinal ? true : entry.value("overwriteNzb").toBool(true));
    job->_queueId  = entry.value("id").toString();
    job->_resumed  = true;
    job->_priority = QueueOrder::priorityFromKey(entry.value("priority").toString());
    job->_held     = entry.value("paused").toBool();
    for (const QJsonValue &val : entry.value("servers").toArray())
        job->_serverKeys << val.toString();

    // continue from the Articles that were on the server, if the prepared files are still the same
    const QJsonObject progress = entry.value("progress").toObject();
    const QJsonArray  pfiles   = progress.value("files").toArray();
    QString why;
    QStringList inputs, entryFiles;
    for (const QJsonValue &v : progress.value("inputs").toArray())
        inputs << QFileInfo(v.toString()).absoluteFilePath();
    for (const QFileInfo &fi : files)
        entryFiles << fi.absoluteFilePath();
    if (pfiles.isEmpty() || inputs != entryFiles)
        why = QString(); // the upload had not started (or the files of the post are others): nothing to continue
    else if (static_cast<qint64>(progress.value("articleSize").toDouble()) != static_cast<qint64>(NgPost::articleSize()))
        why = tr("the Article size has changed");
    else
    {
        QList<ResumeFile> resumeFiles;
        int nbPosted = 0;
        for (const QJsonValue &v : pfiles)
        {
            const QJsonObject o = v.toObject();
            ResumeFile rf;
            rf.file = QFileInfo(o.value("path").toString());
            QFileInfo fresh(rf.file.absoluteFilePath());
            if (!fresh.exists() || fresh.size() != static_cast<qint64>(o.value("size").toDouble())
                    || fresh.lastModified().toMSecsSinceEpoch() != static_cast<qint64>(o.value("mtime").toDouble()))
            {
                why = tr("%1 is not there any more or has changed").arg(QDir::toNativeSeparators(rf.file.absoluteFilePath()));
                break;
            }
            for (const QJsonValue &g : o.value("groups").toArray())
                rf.groups << g.toString();
            const QJsonObject posted = o.value("posted").toObject();
            for (auto it = posted.constBegin(); it != posted.constEnd(); ++it)
            {
                bool ok = false;
                uint part = it.key().toUInt(&ok);
                if (ok && part > 0 && !it.value().toString().isEmpty())
                    rf.posted.insert(part, it.value().toString());
            }
            nbPosted += rf.posted.size();
            resumeFiles << rf;
        }
        if (why.isEmpty())
        {
            job->_continued         = true;
            job->_resumeFiles       = resumeFiles;
            job->_resumeCompressDir = progress.value("compressDir").toString();
            job->_nbAlreadyPosted   = nbPosted;
        }
    }
    if (!why.isEmpty())
        ngPost->_log(tr("%1 can't continue where it stopped (%2): it is posted again from the beginning").arg(
                         QFileInfo(job->_nzbFilePath).fileName(), why));
    return job;
}

void PostingJob::_fillRepostMeta()
{
    if (_isRepost || _repostInfo.isEmpty())
        return;
    _repostInfo.queueId           = _queueId;
    _repostInfo.nzbPath           = _nzbFilePath;
    _repostInfo.grpList           = _grpList;
    _repostInfo.from              = _from;
    _repostInfo.obfuscateArticles = _obfuscateArticles;
    _repostInfo.compressDir       = _compressDir ? _compressDir->absolutePath() : QString();
    _repostInfo.keepRar           = _keepRar;
    _repostInfo.delOriginals      = MB_LoadAtomic(_delFilesAfterPost);
    _repostInfo.movePostedTo      = _movePostedTo;
    _repostInfo.originals         = _originalFiles;
}

void PostingJob::_collectRepostIds(NntpFile *nntpFile)
{
    QHash<uint, QString> postedIds;
    nntpFile->postedMsgIds(postedIds);
    for (const RepostFile &repostFile : _repostSource.files)
    {
        if (repostFile.path != nntpFile->path())
            continue;
        for (const RepostPart &repostPart : repostFile.parts)
        {
            auto it = postedIds.constFind(repostPart.part);
            if (it != postedIds.constEnd() && !it.value().isEmpty())
                _repostIds.append(qMakePair(repostPart.oldMsgId, it.value()));
        }
        break;
    }
}

bool PostingJob::_patchNzb(const QVector<QPair<QString, QString>> &ids, QSet<QString> &fixed)
{
    const QString &nzbPath = _repostSource.nzbPath;
    QFile nzb(nzbPath);
    if (!nzb.open(QIODevice::ReadOnly))
    {
        _error(tr("Error: can't read the nzb file to fix it: %1").arg(nzbPath));
        return false;
    }
    QString content = QString::fromUtf8(nzb.readAll());
    nzb.close();

    for (const QPair<QString, QString> &id : ids)
    {
        const QString oldSegment = QString(">%1</segment>").arg(id.first);
        if (id.first.isEmpty() || !content.contains(oldSegment))
        {
            _error(tr("Error: the Message-ID of an Article is not in the nzb file: %1").arg(id.first));
            continue;
        }
        content.replace(oldSegment, QString(">%1</segment>").arg(id.second));
        fixed.insert(id.first);
    }

    if (fixed.isEmpty())
        return true; // nothing to write

    QSaveFile out(nzbPath);
    if (!out.open(QIODevice::WriteOnly) || out.write(content.toUtf8()) < 0 || !out.commit())
    {
        _error(tr("Error: can't write the fixed nzb file: %1").arg(nzbPath));
        fixed.clear();
        return false;
    }
    return true;
}

void PostingJob::_applyRepost()
{
    _repostApplied = true;
    QSet<QString> fixed;
    if (!_repostIds.isEmpty())
        _patchNzb(_repostIds, fixed);

    // what is still missing: the Articles that are not posted, or posted but not fixed in the nzb
    RepostInfo remaining = _repostSource;
    remaining.files.clear();
    int nbFixed = 0;
    for (const RepostFile &repostFile : _repostSource.files)
    {
        RepostFile left = repostFile;
        left.parts.clear();
        for (const RepostPart &repostPart : repostFile.parts)
        {
            if (fixed.contains(repostPart.oldMsgId))
                ++nbFixed;
            else
                left.parts.append(repostPart);
        }
        if (!left.parts.isEmpty())
            remaining.files.append(left);
    }

    if (nbFixed)
        _logAs(NgPost::LOG_OK, tr("%1 missing Articles posted, the nzb file has been updated: %2").arg(nbFixed).arg(_repostSource.nzbPath));

    if (!remaining.isEmpty())
    {
        _repostInfo = remaining;
        _error(tr("%1 Articles are still missing: they can be posted again.").arg(remaining.nbArticles()));
        return;
    }

    _logAs(NgPost::LOG_OK, tr("All the Articles are now posted."));
    if (!_repostSource.compressDir.isEmpty() && !_repostSource.keepRar)
    {
        QDir(_repostSource.compressDir).removeRecursively();
        _log(tr("Temporary files deleted."));
    }
    if (MB_LoadAtomic(_delFilesAfterPost))
        _delOriginalFiles();
}

void PostingJob::_closeNzb()
{
    if (_nzb)
    {
        if (_nzb->isOpen())
        {
            _nzbStream << "</nzb>\n";
            _nzbStream.flush();
            _nzb->close(); // NZB_POST_CMD and the sendings of the NZB come once the post is complete (NgPost::_afterPostDone)
        }
        _nzbStream.setDevice(nullptr); // the stream must never write into the deleted file
        delete _nzb;
        _nzb = nullptr;
    }

}

void PostingJob::_printStats() const
{
    QString size = postSize();

    int duration = static_cast<int>(_timeStart.elapsed() - _pauseDuration);
    double sec = duration/1000;
    if (_uploadedSize > 5*1024*1024 && duration > 2000 && _nbArticlesFailed == 0)
        _ngPost->_lastUploadSpeed = static_cast<double>(_uploadedSize) / (duration / 1000.);

    QString msgEnd("\n"), ts = QString("[%1] ").arg(timestamp());
    if (!_ngPost->useHMI())
        msgEnd += ts;
    msgEnd += tr("Upload size: %1 in %2 (%3 sec) \
                 => average speed: %4 (%5 connections on %6 threads)\n").arg(size).arg(
            QTime::fromMSecsSinceStartOfDay(duration).toString("hh:mm:ss.zzz")).arg(sec).arg(
                avgSpeed()).arg(_nntpConnections.size()+_closedConnections.size()).arg(_posters.size()*2);

    Diagnostics::instance().event("UPLOAD", QString("end: %1 in %2 s => %3 | %4 connections | articles: %5 ok, %6 failed / %7").arg(
                                      size).arg(sec).arg(avgSpeed()).arg(_nntpConnections.size()+_closedConnections.size()).arg(
                                      _nbArticlesUploaded - _nbArticlesFailed).arg(_nbArticlesFailed).arg(_nbArticlesTotal));
    QString latency = LatencyStats::instance().oneLine();
    if (!latency.isEmpty())
    {
        Diagnostics::instance().event("UPLOAD", latency);
        msgEnd += latency + "\n";
    }
    if (_nbArticlesFailed > 0)
        Diagnostics::instance().anomaly(QString("%1 / %2 articles failed to be uploaded").arg(_nbArticlesFailed).arg(_nbArticlesTotal));

    if (_nbArticlesFailed > 0)
        msgEnd += tr("%1 / %2 articles FAILED to be uploaded (even with %3 retries)...\n").arg(
                      _nbArticlesFailed).arg(_nbArticlesTotal).arg(NntpArticle::nbMaxTrySending());

    if (_compressMs >= 0 || _par2Ms >= 0)
    {
        // where the time went (only when there is more than the upload)
        QStringList phases;
        if (_compressMs >= 0)
            phases << tr("Compression %1").arg(humanDuration(_compressMs));
        if (_par2Ms >= 0)
            phases << tr("par2 %1").arg(humanDuration(_par2Ms));
        phases << tr("Upload %1").arg(humanDuration(duration));
        phases << tr("Total %1").arg(humanDuration(jobDurationMs()));
        if (!_ngPost->useHMI())
            msgEnd += ts;
        msgEnd += phases.join(QString::fromUtf8(" \u00b7 ")) + "\n";
    }

    if (_nzb)
    {
        if (!_ngPost->useHMI())
            msgEnd += ts;
        msgEnd += tr("nzb file: %1\n").arg(_nzbFilePath);
        if (_doCompress)
        {
            if (!_ngPost->useHMI())
                msgEnd += ts;
            msgEnd += tr("file: %1, rar name: %2").arg(_nzbName).arg(_rarName);
            if (!_rarPass.isEmpty())
                msgEnd += tr(", rar pass: %1").arg(_rarPass);
        }
        if (!_ngPost->_urlNzbUpload)
            msgEnd += "\n";
    }

    _logAs(_nbArticlesFailed > 0 ? NgPost::LOG_WARN : NgPost::LOG_OK, msgEnd);
}

qint64 PostingJob::etaSeconds()
{
    if (_phase != Phase::UPLOADING || _isPaused || !_timeStart.isValid() || _plannedSize == 0)
        return -1;
    // clock of the upload without the pauses, speed of the last seconds (smoothed)
    qint64 now = _timeStart.elapsed() - _pauseDuration;
    if (_etaLastMs < 0)
    {
        _etaLastMs    = now;
        _etaLastBytes = _uploadedSize;
    }
    else if (now - _etaLastMs >= 1000)
    {
        double inst = static_cast<double>(_uploadedSize - _etaLastBytes) * 1000. / static_cast<double>(now - _etaLastMs);
        _etaSpeed     = _etaSpeed > 0. ? 0.7 * _etaSpeed + 0.3 * inst : inst;
        _etaLastMs    = now;
        _etaLastBytes = _uploadedSize;
    }
    if (_etaSpeed <= 0. || _uploadedSize >= _plannedSize)
        return -1;
    return static_cast<qint64>(std::ceil(static_cast<double>(_plannedSize - _uploadedSize) / _etaSpeed));
}

QString PostingJob::humanDuration(qint64 ms)
{
    if (ms < 0)
        ms = 0;
    if (ms < 10000)
        return tr("%1 s").arg(ms / 1000., 0, 'f', 1);
    qint64 sec = (ms + 500) / 1000;
    if (sec < 60)
        return tr("%1 s").arg(sec);
    qint64 min = sec / 60;
    if (min < 60)
        return tr("%1 min %2 s").arg(min).arg(sec % 60);
    return tr("%1 h %2 min").arg(min / 60).arg(min % 60);
}



bool PostingJob::startCompressFiles(const QString &cmdRar,
                                   const QString &tmpFolder,
                                   const QString &archiveName,
                                   const QString &pass,
                                   uint volSize)
{
    if (!_canCompress())
        return false;

    // the files of the list may have been moved or deleted since they were added: stop at once with a clear
    // message (7-Zip would search the missing names on all the drives and stay silent for minutes)
    for (const QFileInfo &fi : _files)
    {
        if (!fi.exists())
        {
            _error(tr("ERROR: %1 doesn't exist anymore (moved or deleted?). Remove it from the list and add it again.").arg(
                       QDir::toNativeSeparators(fi.absoluteFilePath())));
            Diagnostics::instance().anomaly(QString("compression not started: missing source %1").arg(fi.absoluteFilePath()));
            return false;
        }
    }
    _procErrLines = 0;

    // 1.: create archive temporary folder
    QString archiveTmpFolder = _createArchiveFolder(tmpFolder, archiveName);
    if (archiveTmpFolder.isEmpty())
        return false;

    _extProc = new QProcess(this);
    connect(_extProc, &QProcess::readyReadStandardOutput, this, &PostingJob::onExtProcReadyReadStandardOutput, Qt::DirectConnection);
    connect(_extProc, &QProcess::readyReadStandardError,  this, &PostingJob::onExtProcReadyReadStandardError,  Qt::DirectConnection);
    connect(_extProc, static_cast<void(QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
            this, &PostingJob::onCompressionFinished, Qt::QueuedConnection);

    _use7z = false;
    // check the program name (7z, 7za, 7zz, 7zr, 7z.exe...) and not the whole path:
    // a folder like "/opt/7zip/" must not turn rar into 7z
    if (QFileInfo(_rarPath).completeBaseName().toLower().startsWith("7z"))
    {
        _use7z = true;
        if (_rarArgs.isEmpty())
            _rarArgs = _ngPost->sDefault7zOptions;
    }
    else
    {
        if (_rarArgs.isEmpty())
            _rarArgs = _ngPost->sDefaultRarExtraOptions;
    }

    // 2.: create rar args (rar a -v50m -ed -ep1 -m0 -hp"$PASS" "$TMP_FOLDER/$RAR_NAME.rar" "${FILES[@]}")
//    QStringList args = {"a", "-idp", "-ep1", compressLevel, QString("%1/%2.rar").arg(archiveTmpFolder).arg(archiveName)};
    QStringList args = NgPost::splitArgs(_rarArgs); // respects the double quotes (and ignores multiple spaces)
    if (!args.contains("a"))
        args.prepend("a");
    if (!_use7z && !args.contains("-idp"))
        args << "-idp";
    // The archive password is NOT put on the command line anymore (it would be visible in the
    // process list / Task Manager): 7z reads it on its standard input, rar from the environment variables
    // RAR (before version 7.10) and RARINISWITCHES (7.10 and later).
    // Fallback on the command line only for passwords that those channels can't carry safely
    // (non ASCII characters for both, double quotes for rar).
    QByteArray passForStdin;
    if (!pass.isEmpty())
    {
        bool asciiOnly = true;
        for (const QChar &c : pass)
        {
            if (c.unicode() < 0x20 || c.unicode() > 0x7E)
            {
                asciiOnly = false;
                break;
            }
        }
        if (_use7z)
        {
            if (!args.contains("-mhe=on"))
                args << "-mhe=on";
            if (asciiOnly)
            {
                args << "-p"; // empty => 7z asks it on stdin (twice on some versions to verify)
                passForStdin = QString("%1\n%1\n").arg(pass).toLatin1();
            }
            else
                args << QString("-p%1").arg(pass);
        }
        else
        {
            if (asciiOnly && !pass.contains('"'))
            {
                // RAR 7.10 and later read their default switches from RARINISWITCHES, older versions from RAR
                // (the new RAR variable is only the path of the program in many scripts): set both, keeping
                // the user's own default switches
                QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
                const QString hp = QString("-hp\"%1\"").arg(pass);
                for (const char *name : {"RAR", "RARINISWITCHES"})
                {
                    const QString cur = env.value(name);
                    // a RAR variable holding the path of the program is not a list of switches: leave it as it is
                    if (cur.isEmpty() || cur.startsWith('-'))
                        env.insert(name, QString("%1%2%3").arg(cur, cur.isEmpty() ? "" : " ", hp));
                }
                _extProc->setProcessEnvironment(env);
            }
            else
                args << QString("-hp%1").arg(pass);
        }
    }
    if (volSize > 0 || _useRarMax)
    {
        if (_useRarMax)
        {
            qint64 postSize = 0;
            for (const QFileInfo &fileInfo : _files)
            {
                if (fileInfo.isDir())
                    postSize += _dirSize(fileInfo.absoluteFilePath());
                else
                    postSize += fileInfo.size();
            }
            volSize = PostPreview::volumeSizeMB(postSize, volSize, true, _ngPost->_rarMax); // the same rule as the preview

#ifdef __DEBUG__
            qDebug() << tr("postSize: %1 MB => volSize: %2").arg(postSize / (1024*1024)).arg(volSize);
#endif
            if (_ngPost->debugMode())
                _log(tr("postSize: %1 MB => volSize: %2").arg(postSize / (1024*1024)).arg(volSize));
        }
        args << QString("-v%1m").arg(volSize);
        _splitArchive = true;
    }

#if defined( Q_OS_WIN )
    if (archiveTmpFolder.startsWith("//"))
        archiveTmpFolder.replace(QRegExp("^//"), "\\\\");
#endif
    args << QString("%1/%2.%3").arg(archiveTmpFolder, archiveName, _use7z ? "7z" : "rar");


    if (_obfuscateFileName)
    {
        _files.clear();
        for (const QFileInfo &fileInfo : _originalFiles)
        {
            QString obfuscatedName = QString("%1/%2").arg(fileInfo.absolutePath(), _ngPost->randomPass(_ngPost->_lengthName)),
                    fileName = fileInfo.absoluteFilePath();

            if (QFile::rename(fileName, obfuscatedName))
            {
                _obfuscatedFileNames.insert(obfuscatedName, fileName);
                _files << QFileInfo(obfuscatedName);
            }
            else
            {
                _files << fileInfo;
                _error(tr("Couldn't rename file %1").arg(fileName));
            }
        }
    }


    bool hasDir = false;
    if (_files.size() == 1)
    { // Only remove rar root folder if there is only ONE folder AND RAR_NO_ROOT_FOLDER is set
        const QFileInfo &fileInfo = _files.first();
        QString path = fileInfo.absoluteFilePath();
#if defined( Q_OS_WIN )
        if (path.startsWith("//"))
            path.replace(QRegExp("^//"), "\\\\");
#endif
        if (fileInfo.isDir())
        {
            hasDir = true;
            if (_ngPost->removeRarRootFolder())
                path += "/";
        }
        args << path;
    }
    else
    {
        for (const QFileInfo &fileInfo : _files)
        {
            QString path = fileInfo.absoluteFilePath();
#if defined( Q_OS_WIN )
            if (path.startsWith("//"))
                path.replace(QRegExp("^//"), "\\\\");
#endif
            if (fileInfo.isDir())
                hasDir = true;
            args << path;
        }
    }

    // 7-Zip takes the folders by name with their content: "-r" is useless for it and, when a path doesn't exist
    // anymore, makes it search the name on all the drives
    if (hasDir && !_use7z && !args.contains("-r"))
        args << "-r";

    // 3.: launch rar
    if (_ngPost->debugMode() || !fromGuiForm())
        _logAs(NgPost::LOG_PHASE, QString("[%1] %2: %3 %4\n").arg(timestamp()).arg(tr("Compressing files")).arg(cmdRar).arg(args.join(" ")));
    else
        _logAs(NgPost::LOG_PHASE, QString("%1...\n").arg(tr("Compressing files")));
    _limitProcDisplay = false;
    _diagRegisterPost();
    Diagnostics::instance().event("COMPRESS", QString("start: %1 %2 | input: %3 in %4 file(s)/folder(s) | tmp: %5").arg(
                                      cmdRar, args.join(" "), Diagnostics::humanSize(_diagInputSize)).arg(
                                      (_originalFiles.isEmpty() ? _files : _originalFiles).size()).arg(archiveTmpFolder));
    _diagCompressing = true;
    _diagFirstOut = _diagLastOut = _diagProcDone = -1;
    _diagNbOut = 0;
    _diagOutTail.clear();
    // exact moment when the compressor exits (the "finished" slot is queued: it could run later)
    connect(_extProc, static_cast<void(QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished), this,
            [this](){ if (_diagCompressing && _diagProcDone < 0) _diagProcDone = _diagTimer.elapsed(); }, Qt::DirectConnection);
    connect(_extProc, &QProcess::started, this,
            [this](){ if (_diagCompressing) Diagnostics::instance().event("COMPRESS", QString("process started after %1 ms").arg(_diagTimer.elapsed())); },
            Qt::DirectConnection);
    _phase = Phase::COMPRESSING;
    _diagTimer.start();
    _extProc->start(cmdRar, args);
    if (!passForStdin.isEmpty())
    {
        _extProc->write(passForStdin);
        _extProc->closeWriteChannel();
    }

#ifdef __DEBUG__
    _log("[PostingJob::_compressFiles] compression started...");
#endif

    return true;
}


void PostingJob::_diagRegisterPost()
{
    if (_diagRegistered)
        return;
    _diagRegistered = true;
    Diagnostics &diag = Diagnostics::instance();
    _diagInputSize = 0;
    for (const QFileInfo &fileInfo : (_originalFiles.isEmpty() ? _files : _originalFiles))
    {
        QString label = diag.nextInputLabel();
        diag.addSecret(fileInfo.absoluteFilePath(), label);
        diag.addSecret(QDir::toNativeSeparators(fileInfo.absoluteFilePath()), label);
        diag.addSecret(fileInfo.fileName(), label);
        if (fileInfo.completeBaseName().size() >= 5)
            diag.addSecret(fileInfo.completeBaseName(), label);
        _diagInputSize += fileInfo.isDir() ? _dirSize(fileInfo.absoluteFilePath()) : fileInfo.size();
    }
    diag.addSecret(_nzbName, "<nzb>");
    diag.addSecret(QFileInfo(_nzbName).completeBaseName(), "<nzb>");
    diag.addSecret(_rarName, "<archive>");
    diag.addSecret(_rarPass, "<password>");
}

void PostingJob::onCompressionFinished(int exitCode)
{
    {
        qint64 ms = _diagTimer.isValid() ? _diagTimer.elapsed() : 0;
        QString msg = QString("end: exit code %1 | %2 in %3 s").arg(exitCode).arg(
                    Diagnostics::humanSize(_diagInputSize)).arg(ms / 1000.0, 0, 'f', 1);
        if (exitCode == 0) // the speed of a compression that failed means nothing
            msg += " => " + Diagnostics::speed(_diagInputSize, ms);
        Diagnostics::instance().event("COMPRESS", msg);
        _compressMs = ms;
        if (_diagCompressing)
        {
            QString tail = ProcessText::decode(_diagOutTail).trimmed().replace('\r', ' ').replace('\n', " | ");
            Diagnostics::instance().event("COMPRESS", QString("compressor exited after %1 ms, slot run after %2 ms | output: %3 chunk(s), first after %4 ms, last after %5 ms | end of the output: %6").arg(
                                              _diagProcDone).arg(ms).arg(_diagNbOut).arg(_diagFirstOut).arg(_diagLastOut).arg(tail.right(300)));
            _diagCompressing = false;
            _diagProcDone    = 0;
        }
        if (exitCode != 0)
            Diagnostics::instance().anomaly(QString("compression failed (exit code %1)").arg(exitCode));
        else if (_diagInputSize >= 20*1024*1024 && ms > 0 && _diagInputSize * 1000. / ms < 20.*1024*1024)
        {
            // the compressor said nothing for a long time before starting to pack: it was reading the source files
            // (slow disk, antivirus scanning each file, network drive), the temporary folder is not the suspect
            const qint64 silenceMs = _diagFirstOut >= 0 ? _diagFirstOut : ms;
            const bool slowSource = silenceMs > 30000 && silenceMs * 2 > ms;
            Diagnostics::instance().anomaly(QString("slow compression: %1 for %2 (expected more than 20 MB/s, %3)").arg(
                                                Diagnostics::speed(_diagInputSize, ms), Diagnostics::humanSize(_diagInputSize),
                                                slowSource
                                                ? QString("the compressor waited %1 s before its first output: the SOURCE files are slow to read, "
                                                          "check the disk (SMART), the antivirus (exclude the folder) or the network drive; "
                                                          "copying the files to another disk can confirm it").arg(silenceMs / 1000.0, 0, 'f', 1)
                                                : QString("check the temporary folder: synced folder, antivirus, network or slow disk")));
        }
    }
    if (_ngPost->debugMode())
        _log(tr("=> rar exit code: %1\n").arg(exitCode));
    else
        _log("\n");
    if (exitCode == 0)
        _logAs(NgPost::LOG_PHASE, tr("Compression done in %1").arg(humanDuration(_compressMs)));


#ifdef __DEBUG__
    _log("[PostingJob::_compressFiles] compression finished...");
#endif

    if (_obfuscateFileName && !MB_LoadAtomic(_delFilesAfterPost) )
    {
        for (auto it = _obfuscatedFileNames.cbegin(), itEnd = _obfuscatedFileNames.cend(); it != itEnd; ++it)
            QFile::rename(it.key(), it.value());
    }


    if (exitCode != 0)
    {
        _error(tr("Error during compression: %1").arg(exitCode));
        _cleanCompressDir();
        emit postingFinished();
    }
    else if (!_use7z && !_rarPass.isEmpty() && !_rarArchiveIsProtected())
    {
        // never upload files that the user wants protected without the password
        _error(tr("ERROR: the RAR archive has been created WITHOUT the password. The post is stopped: nothing has been uploaded. "
                  "Update RAR or use 7-Zip (see the Compression settings)."));
        Diagnostics::instance().anomaly("the RAR archive was created without the password (the compressor ignored the switch -hp)");
        _cleanCompressDir();
        emit postingFinished();
    }
    else
    {
        if (_doPar2)
        {
            disconnect(_extProc, static_cast<void(QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
                       this, &PostingJob::onCompressionFinished);
            if (!startGenPar2(_tmpPath, _rarName, _par2Pct))
            {
                _cleanCompressDir();
                emit postingFinished();
            }
        }
        else
        {
            _packed = true;
            _cleanExtProc();
            if (this == _ngPost->_activeJob)
                _postFiles();

            emit packingDone();
        }
    }
}

// Lists the first volume of the RAR archive without any password: if RAR lists the files with no complaint
// and without saying that they are encrypted, the password was not applied.
// Any doubt (program not started, no archive found, timeout) is NOT an error: only a clear answer stops the post.
bool PostingJob::_rarArchiveIsProtected()
{
    if (!_compressDir)
        return true;
    QStringList volumes = _compressDir->entryList(QStringList() << "*.rar", QDir::Files, QDir::Name);
    if (volumes.isEmpty())
        return true;
    QProcess proc;
    proc.setProgram(_rarPath);
    proc.setArguments({"lt", "-idp", _compressDir->absoluteFilePath(volumes.first())});
    proc.setProcessChannelMode(QProcess::MergedChannels);
    proc.start();
    if (!proc.waitForStarted(10000))
        return true;
    proc.closeWriteChannel(); // no password can be typed: an encrypted archive makes RAR stop
    if (!proc.waitForFinished(60000))
    {
        proc.kill();
        proc.waitForFinished(2000);
        return true;
    }
    const QString out = ProcessText::decode(proc.readAll()).toLower();
    Diagnostics::instance().event("COMPRESS", QString("check of the password: exit code %1 | %2").arg(proc.exitCode()).arg(out.right(200).simplified()));
    if (proc.exitCode() != 0)
        return true; // RAR could not list it (password asked, other error): not a proof that it is open
    // with "lt" RAR writes "Flags: encrypted" for each protected file (a file NAMED encrypted does not count)
    return out.contains(QRegularExpression("flags:[^\\n]*encrypted"));
}

bool PostingJob::startGenPar2(const QString &tmpFolder,
                     const QString &archiveName,
                     uint redundancy)
{
    if (!_canGenPar2())
        return false;

    const bool useParPar = _ngPost->useParPar();

    QStringList args;
    if (_ngPost->_par2Args.isEmpty())
    {
        if (useParPar) // ParPar doesn't understand the par2cmdline syntax
            args << "-s5M" << QString("-r%1%").arg(redundancy) << "-m1024M" << "--progress" << "stdout" << "-q";
        else
            args << "c" << "-l" << "-m1024" << QString("-r%1").arg(redundancy);
    }
    else
        args << NgPost::splitArgs(_ngPost->_par2Args);
    QString archiveTmpFolder = QString("%1/%2").arg(tmpFolder, archiveName);

    // we've already compressed => we gen par2 for the files in the archive folder
    if (_extProc)
    {
        if (useParPar && args.last().trimmed() != "-o")
            args << "-o";
        args << QString("%1/%2.par2").arg(archiveTmpFolder, archiveName);
        if (useParPar)
              args << "-R" << archiveTmpFolder;
        else
        {
            if (_use7z)
                args << QString("%1/%2.7z%3").arg(archiveTmpFolder, archiveName, _splitArchive ? "*": "");
            else
                args << QString("%1/%2*rar").arg(archiveTmpFolder, archiveName);

            if (_ngPost->_par2Args.isEmpty() && (_ngPost->debugMode() || !fromGuiForm()))
                args << "-q"; // remove the progressbar bar
        }
    }
    else
    { // par2 generation only => can't use folders or files from different drive (Windows)
        QString basePath = _files.first().absolutePath();
        if (useParPar)
        {
            args << "-f" << "basename";
            if (args.last().trimmed() != "-o")
                args << "-o";
            args << QString("%1/%2.par2").arg(archiveTmpFolder, archiveName);
        }
        else
        {
#if defined( Q_OS_WIN )
            QString basePathWin(basePath);
            basePathWin.replace("/", "\\");
            if (_ngPost->useMultiPar())
                args << QString("/d%1").arg(basePathWin);
            else
                args <<"-B" << basePathWin;
            QString par2File = QString("%1/%2.par2").arg(archiveTmpFolder, archiveName);
            par2File.replace("/", "\\");
            args << par2File;
#else
            args << "-B" << basePath;
            args << QString("%1/%2.par2").arg(archiveTmpFolder, archiveName);
#endif
        }

        for (const QFileInfo &fileInfo : _files)
        {
            if (fileInfo.isDir()) {
                _error(tr("you can't post folders without compression..."));
                return false;
            }
            QString path = fileInfo.absoluteFilePath();
#if defined( Q_OS_WIN )
            if (!useParPar && basePath != fileInfo.absolutePath()){
//                _error(tr("Due to par2 software limitation and to avoid unnecessary copies, all files must be in the same folder..."));
                _error(tr("only ParPar allows to generate par2 for files from different folders... you should consider using it ;)"));
                return false;
            }
            path.replace("/", "\\");
#endif
            args << path;
        }

        QString archiveTmpFolder = _createArchiveFolder(tmpFolder, archiveName);
        if (archiveTmpFolder.isEmpty())
            return false;

        _extProc = new QProcess(this);
        connect(_extProc, &QProcess::readyReadStandardOutput, this, &PostingJob::onExtProcReadyReadStandardOutput, Qt::DirectConnection);
        connect(_extProc, &QProcess::readyReadStandardError,  this, &PostingJob::onExtProcReadyReadStandardError,  Qt::DirectConnection);
    }

    connect(_extProc, static_cast<void(QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
            this, &PostingJob::onGenPar2Finished, Qt::QueuedConnection);

    if (_ngPost->debugMode() || !fromGuiForm())
        _logAs(NgPost::LOG_PHASE, QString("[%1] %2: %3 %4").arg(timestamp()).arg(tr("Generating par2")).arg(_ngPost->_par2Path).arg(args.join(" ")));
    else
        _logAs(NgPost::LOG_PHASE, QString("%1...\n").arg(tr("Generating par2")));
    if (!_ngPost->useParPar())
        _limitProcDisplay = true;
    _nbProcDisp = 0;
    _diagRegisterPost();
    _diagCompressing = false;
    Diagnostics::instance().event("PAR2", QString("start: %1 %2").arg(_ngPost->_par2Path, args.join(" ")));
    _phase = Phase::PAR2;
    _diagTimer.start();
    _extProc->start(_ngPost->_par2Path, args);    

    return true;
}

void PostingJob::onGenPar2Finished(int exitCode)
{
    {
        qint64 ms = _diagTimer.isValid() ? _diagTimer.elapsed() : 0;
        _par2Ms = ms;
        Diagnostics::instance().event("PAR2", QString("end: exit code %1 | %2 in %3 s => %4").arg(exitCode).arg(
                                          Diagnostics::humanSize(_diagInputSize)).arg(ms / 1000.0, 0, 'f', 1).arg(
                                          Diagnostics::speed(_diagInputSize, ms)));
        if (exitCode != 0)
            Diagnostics::instance().anomaly(QString("par2 generation failed (exit code %1)").arg(exitCode));
        else if (_diagInputSize >= 20*1024*1024 && ms > 0 && _diagInputSize * 1000. / ms < 10.*1024*1024)
            Diagnostics::instance().anomaly(QString("slow par2 generation: %1 for %2 (is ParPar used?)").arg(
                                                Diagnostics::speed(_diagInputSize, ms), Diagnostics::humanSize(_diagInputSize)));
    }
    if (_ngPost->debugMode())
        _log(tr("=> par2 exit code: %1\n").arg(exitCode));
    else
        _log("\n");
    if (exitCode == 0)
        _logAs(NgPost::LOG_PHASE, tr("par2 generated in %1").arg(humanDuration(_par2Ms)));

    _cleanExtProc();

    if (exitCode != 0)
    {
        _error(tr("Error during par2 generation: %1").arg(exitCode));
        _cleanCompressDir();
        emit postingFinished();
    }
    else
    {
        _packed = true;
        if (this == _ngPost->_activeJob)
            _postFiles();

        emit packingDone();
    }
}


void PostingJob::_cleanExtProc()
{
    delete _extProc;
    _extProc = nullptr;
    if (_ngPost->debugFull())
        _log(tr("External process deleted."));
}

void PostingJob::_cleanCompressDir()
{
    if (!_keepRar)
        _compressDir->removeRecursively();
    if (_ngPost->debugMode())
        _log(tr("Compressed files deleted."));
}

QString PostingJob::_createArchiveFolder(const QString &tmpFolder, const QString &archiveName)
{
    QString archiveTmpFolder = QString("%1/%2").arg(tmpFolder).arg(archiveName);
    _compressDir = new QDir(archiveTmpFolder);
    if (_compressDir->exists() && _resumed)
    {
        // left by the interrupted post that we're starting again: it's ours, we can remove it
        _log(tr("Removing the temporary folder of the interrupted post: %1").arg(archiveTmpFolder));
        _compressDir->removeRecursively();
    }
    if (_compressDir->exists())
    {
        _error(tr("The temporary directory '%1' already exists... (either remove it or change the archive name)").arg(archiveTmpFolder));
        delete _compressDir;
        _compressDir = nullptr;
        return QString();
    }
    else
    {
        if (!_compressDir->mkpath("."))
        {
            _error(tr("Couldn't create the temporary folder: '%1'...").arg(archiveTmpFolder));
            delete _compressDir;
            _compressDir = nullptr;
            return QString();
        }
    }
    return archiveTmpFolder;
}


void PostingJob::onExtProcReadyReadStandardOutput()
{
    const QByteArray data = _extProc->readAllStandardOutput();
    if (_diagCompressing)
    {
        qint64 ms = _diagTimer.elapsed();
        if (_diagFirstOut < 0)
            _diagFirstOut = ms;
        _diagLastOut = ms;
        ++_diagNbOut;
        _diagOutTail.append(data);
        if (_diagOutTail.size() > 1000)
            _diagOutTail = _diagOutTail.right(1000);
    }
    if (_ngPost->debugMode())
        _log(ProcessText::decode(data), false);
    else if (_isActiveJob)
    {
        if (!_limitProcDisplay || ++_nbProcDisp%42 == 0)
            _log("*", false);
    }
}

void PostingJob::onExtProcReadyReadStandardError()
{
    const QString text = ProcessText::decode(_extProc->readAllStandardError());
    QStringList lines = text.split('\n');
    lines.removeAll(QString());
    static const int sMaxProcErrLines = 20;
    for (const QString &line : lines)
    {
        if (line.trimmed().isEmpty())
            continue;
        ++_procErrLines;
        if (_procErrLines <= sMaxProcErrLines)
            _error(line);
        else if (_procErrLines == sMaxProcErrLines + 1)
            _error(tr("... more messages from the compression program are not shown (see the diagnostic report)."));
    }
    if (_diagCompressing && !lines.isEmpty())
    {
        _diagOutTail.append(text.toUtf8());
        if (_diagOutTail.size() > 1000)
            _diagOutTail = _diagOutTail.right(1000);
    }
}


bool PostingJob::_checkTmpFolder() const
{
    if (_tmpPath.isEmpty())
    {
        _error(tr("NO_POSSIBLE_COMPRESSION: You must define the temporary directory..."));
        return false;
    }

    QFileInfo fi(_tmpPath);
    if (!fi.exists() || !fi.isDir() || !fi.isWritable())
    {
        _error(tr("ERROR: the temporary directory must be a WRITABLE directory..."));
        return false;
    }

    return true;
}

qint64 PostingJob::_dirSize(const QString &path)
{
    qint64 size = 0;
    QDir dir(path);
    for(const QFileInfo &fi: dir.entryInfoList(QDir::Files|QDir::Hidden|QDir::System|QDir::Dirs|QDir::NoDotAndDotDot)) {
        if (fi.isDir())
            size += _dirSize(fi.absoluteFilePath());
        else
            size+= fi.size();
    }
    return size;
}


bool PostingJob::_canCompress() const
{
    //1.: the _tmp_folder must be writable
    if (!_checkTmpFolder())
        return false;

    //2.: check _rarPath is executable
    QFileInfo fi(_rarPath);
    if (!fi.exists() || !fi.isFile() || !fi.isExecutable())
    {
        _error(tr("ERROR: the RAR path is not executable..."));
        return false;
    }

    return true;
}

bool PostingJob::_canGenPar2() const
{
    //1.: the _tmp_folder must be writable
    if (!_checkTmpFolder())
        return false;

    //2.: check _ is executable
    QFileInfo fi(_ngPost->_par2Path);
    if (!fi.exists() || !fi.isFile() || !fi.isExecutable())
    {
        _error(tr("ERROR: par2 is not available..."));
        return false;
    }

    return true;
}
