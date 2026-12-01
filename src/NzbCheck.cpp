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

#include "NzbCheck.h"
#include "nntp/NntpServerParams.h"
#include <cmath>

#include <QFile>
#include <QFileInfo>
#include <QXmlStreamReader>
#include <QCoreApplication>
#include <QRegularExpression>
#include <QTime>

NzbCheck::NzbCheck() : QObject(), _cout(stdout), _cerr(stderr)
{
    connect(&_checker, &ArticleChecker::finished, this, &NzbCheck::onFinished);
    connect(&_checker, &ArticleChecker::logMessage, this, [this](const QString &msg) {
        _cerr << (_dispProgressBar ? "\n" : "") << msg << "\n" << MB_FLUSH;
    });
    connect(&_progressTimer, &QTimer::timeout, this, &NzbCheck::onRefreshProgressBar);
}

NzbCheck::~NzbCheck()
{
    _progressTimer.stop();
}

QString NzbCheck::NzbFile::name() const
{
    // yEnc subjects: [1/3] - "name.ext" yEnc (1/12)
    static const QRegularExpression quoted("\"([^\"]+)\"");
    QRegularExpressionMatch m = quoted.match(subject);
    return m.hasMatch() ? m.captured(1) : subject;
}

bool NzbCheck::readNzbFiles(const QString &nzbPath, QList<NzbFile> &files, QString &error)
{
    static const QRegularExpression yencSubject("^\\[\\d+/\\d+\\]\\s+.+\\(\\d+/(\\d+)\\)$");
    files.clear();
    QFile file(nzbPath);
    if (!file.open(QIODevice::ReadOnly|QIODevice::Text))
    {
        error = tr("Can't open the nzb file %1").arg(nzbPath);
        return false;
    }
    QXmlStreamReader xml(&file);
    while (!xml.atEnd())
    {
        if (xml.readNext() != QXmlStreamReader::StartElement || xml.name().compare(QLatin1String("file")) != 0)
            continue;
        NzbFile f;
        f.subject = xml.attributes().value("subject").toString();
        QRegularExpressionMatch match = yencSubject.match(f.subject);
        int nbArticles = 0, nbExpected = match.hasMatch() ? match.captured(1).toInt() : 0;
        while (!xml.atEnd())
        {
            QXmlStreamReader::TokenType type = xml.readNext();
            if (type == QXmlStreamReader::EndElement && xml.name().compare(QLatin1String("file")) == 0)
                break;
            if (type == QXmlStreamReader::StartElement && xml.name().compare(QLatin1String("segment")) == 0)
            {
                ++nbArticles;
                QString id = xml.readElementText().trimmed();
                if (!id.isEmpty())
                    f.msgIds << id;
            }
        }
        if (nbArticles < nbExpected)
            f.missingInNzb = nbExpected - nbArticles;
        files << f;
    }
    if (xml.hasError())
    {
        error = tr("The nzb file can't be read: %1 (line %2)").arg(xml.errorString()).arg(xml.lineNumber());
        return false;
    }
    return true;
}

bool NzbCheck::readNzb(const QString &nzbPath, QStringList &msgIds, int &missingInNzb, QString &error, QStringList *problems)
{
    msgIds.clear();
    missingInNzb = 0;
    QList<NzbFile> files;
    if (!readNzbFiles(nzbPath, files, error))
        return false;
    for (const NzbFile &f : files)
    {
        msgIds += f.msgIds;
        missingInNzb += f.missingInNzb;
        if (f.missingInNzb && problems)
            *problems << tr("%1 missing Article(s) in the nzb for '%2'").arg(f.missingInNzb).arg(f.subject);
    }
    return true;
}

QList<NntpServerParams*> NzbCheck::checkServers(const QList<NntpServerParams*> &servers)
{
    QList<NntpServerParams*> marked, enabled;
    for (NntpServerParams *srv : servers)
    {
        if (srv->nzbCheck) // even if it is disabled: a server can be used only to check
            marked << srv;
        if (srv->enabled)
            enabled << srv;
    }
    return marked.isEmpty() ? enabled : marked;
}

int NzbCheck::parseNzb(const QString &nzbPath)
{
    _nzbPath = nzbPath;
    QString error;
    QStringList problems;
    if (!readNzb(nzbPath, _msgIds, _nbMissingInNzb, error, &problems))
    {
        _cerr << error << "\n" << MB_FLUSH;
        return -1;
    }
    if (!_quietMode)
    {
        for (const QString &p : problems)
            _cout << "- " << p << "\n";
        _cout << tr("%1 has %2 articles").arg(QFileInfo(_nzbPath).fileName()).arg(_msgIds.size()) << "\n" << MB_FLUSH;
    }
    return _msgIds.size();
}

void NzbCheck::checkPost(const QList<NntpServerParams*> &nntpServers)
{
    _timeStart.start();
    _checker.setDebug(_debug != 0);
    _checker.setServers(checkServers(nntpServers));
    if (_dispProgressBar)
        _progressTimer.start(sRefreshRate);
    _checker.start(_msgIds);
}

void NzbCheck::onRefreshProgressBar()
{
    int total = qMax(1, _checker.nbToDo());
    int done  = _checker.nbDone();
    float ratio = static_cast<float>(done) / total;
    int pos = static_cast<int>(std::floor(ratio * sProgressWidth));
    _cout << "\r[";
    for (int i = 0; i < sProgressWidth; ++i)
        _cout << (i < pos ? "=" : i == pos ? ">" : " ");
    _cout << "] " << int(ratio * 100) << " %" << " (" << done << " / " << _checker.nbToDo() << ")" << MB_FLUSH;
}

void NzbCheck::onFinished()
{
    if (_dispProgressBar)
    {
        _progressTimer.stop();
        onRefreshProgressBar();
        _cout << "\n" << MB_FLUSH;
    }
    const ArticleChecker::Result &res = _checker.result();
    _nbMissing   = res.missing.size();
    _nbUnchecked = res.unchecked.size();
    if (!_quietMode)
    {
        for (const QString &id : res.missing)
            _cout << tr("+ Missing Article on server: ") << "<" << id << ">\n";
        qint64 duration = _timeStart.elapsed();
        _cout << tr("Nb Missing Article(s): %1/%2 (check done in %3 (%4 sec) on %5)").arg(
                     _nbMissingInNzb + _nbMissing).arg(_msgIds.size() + _nbMissingInNzb).arg(
                     QTime::fromMSecsSinceStartOfDay(static_cast<int>(duration)).toString("hh:mm:ss.zzz")).arg(
                     std::round(1. * duration / 1000)).arg(_checker.serverNames()) << "\n";
        if (_nbUnchecked)
            _cout << tr("Article(s) that could not be checked: %1").arg(_nbUnchecked) << "\n";
        _cout << MB_FLUSH;
    }
    qApp->quit();
}
