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


#include "PostPreview.h"
#include "NfoWriter.h"
#include "PostChecker.h"
#include <QDirIterator>
#include <QFileInfo>
#include <QCoreApplication>


uint PostPreview::volumeSizeMB(qint64 sourceBytes, uint rarSizeMB, bool useRarMax, uint rarMax)
{
    uint volSize = rarSizeMB;
    if (useRarMax && rarMax > 0)
    {
        const qint64 postSize = sourceBytes / (1024 * 1024); // in MB
        if (volSize > 0)
        {
            if (postSize / volSize > static_cast<qint64>(rarMax))
                volSize = static_cast<uint>(postSize / rarMax) + 1;
        }
        else
            volSize = static_cast<uint>(postSize / rarMax) + 1;
    }
    return volSize;
}

PostPreview::Result PostPreview::compute(const Input &in)
{
    Result r;
    r.sourceBytes = in.sourceBytes;
    r.nbFiles     = in.nbFiles;
    r.nbItems     = in.nbItems;
    r.compress    = in.compress;
    const qint64 art = in.articleSize > 0 ? in.articleSize : 716800;
    auto articles = [art](qint64 bytes) { return bytes > 0 ? (bytes + art - 1) / art : 0; };

    if (in.par2)
        r.par2Bytes = in.sourceBytes * in.par2Pct / 100;
    r.uploadBytes = in.sourceBytes + r.par2Bytes;

    if (in.compress)
    {
        const uint vol = volumeSizeMB(in.sourceBytes, in.rarSizeMB, in.useRarMax, in.rarMax);
        if (vol > 0 && in.sourceBytes > 0)
        {
            const qint64 volBytes = static_cast<qint64>(vol) * 1024 * 1024;
            r.nbVolumes   = static_cast<int>((in.sourceBytes + volBytes - 1) / volBytes);
            r.volumeBytes = volBytes;
            const qint64 last = in.sourceBytes - static_cast<qint64>(r.nbVolumes - 1) * volBytes;
            r.nbArticles = static_cast<qint64>(r.nbVolumes - 1) * articles(volBytes) + articles(last);
        }
        else
        {
            r.nbVolumes  = in.sourceBytes > 0 ? 1 : 0;
            r.nbArticles = articles(in.sourceBytes);
        }
        r.tmpNeeded = in.sourceBytes + r.par2Bytes;
    }
    else
    {   // the files as they are: each one has its own Articles (the exact number needs each size: this is a good estimate)
        r.nbArticles = articles(in.sourceBytes) + (in.nbFiles > 1 ? in.nbFiles / 2 : 0);
        r.tmpNeeded  = r.par2Bytes;
    }
    r.nbArticles += articles(r.par2Bytes);

    r.tmpFree  = in.freeBytesTmp;
    r.lowSpace = in.freeBytesTmp >= 0 && r.tmpNeeded > 0 && in.freeBytesTmp < r.tmpNeeded + r.tmpNeeded / 20;

    double speed = in.speedBps;
    if (in.limitBps > 0 && (speed <= 0 || speed > in.limitBps))
        speed = in.limitBps;
    r.speedBps = speed;
    if (speed > 0 && r.uploadBytes > 0)
        r.uploadSec = static_cast<qint64>(r.uploadBytes / speed);
    return r;
}

void PostPreview::measure(const QFileInfoList &items, qint64 &bytes, int &nbFiles)
{
    bytes = 0;
    nbFiles = 0;
    for (const QFileInfo &fi : items)
    {
        if (fi.isDir())
        {
            QDirIterator it(fi.absoluteFilePath(), QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
            while (it.hasNext())
            {
                it.next();
                bytes += it.fileInfo().size();
                ++nbFiles;
            }
        }
        else if (fi.isFile())
        {
            bytes += fi.size();
            ++nbFiles;
        }
    }
}

QStringList PostPreview::lines(const Result &r)
{
    QStringList l;
    l << QCoreApplication::translate("PostPreview", "Files: %1 in %2 item(s), %3").arg(r.nbFiles).arg(r.nbItems).arg(NfoWriter::humanSize(r.sourceBytes));
    if (r.compress)
    {
        if (r.nbVolumes > 1)
            l << QCoreApplication::translate("PostPreview", "Archives: about %1 volumes of %2").arg(r.nbVolumes).arg(NfoWriter::humanSize(r.volumeBytes));
        else
            l << QCoreApplication::translate("PostPreview", "Archives: one archive");
    }
    else
        l << QCoreApplication::translate("PostPreview", "Archives: none, the files are posted as they are");
    l << (r.par2Bytes > 0 ? QCoreApplication::translate("PostPreview", "par2: about %1").arg(NfoWriter::humanSize(r.par2Bytes)) : QCoreApplication::translate("PostPreview", "par2: none"));
    l << QCoreApplication::translate("PostPreview", "To upload: about %1 in about %2 Articles").arg(NfoWriter::humanSize(r.uploadBytes)).arg(r.nbArticles);
    QString time = PostChecker::durationText(r.uploadBytes, r.speedBps);
    l << (time.isEmpty() ? QCoreApplication::translate("PostPreview", "Upload time: shown after the first post") : QCoreApplication::translate("PostPreview", "Upload time: about %1 (the upload only: archives and par2 take more time)").arg(time));
    if (r.tmpNeeded > 0)
    {
        QString s = QCoreApplication::translate("PostPreview", "Temporary space: about %1 needed").arg(NfoWriter::humanSize(r.tmpNeeded));
        if (r.tmpFree >= 0)
            s += QCoreApplication::translate("PostPreview", ", %1 free").arg(NfoWriter::humanSize(r.tmpFree));
        if (r.lowSpace)
            s += QStringLiteral(" - ") + QCoreApplication::translate("PostPreview", "not enough space");
        l << s;
    }
    return l;
}
