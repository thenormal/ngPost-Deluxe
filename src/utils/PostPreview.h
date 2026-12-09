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


#ifndef POSTPREVIEW_H
#define POSTPREVIEW_H

#include <QFileInfoList>
#include <QString>

/*!
 * \brief What a post will be, worked out before it is made: how many archives, par2, Articles, how much to upload, how much
 * temporary space it needs and about how long the upload takes. No access to the program state: easy to test.
 * It is an estimate: the archive is supposed to be as big as the files (the media can't be compressed).
 */
class PostPreview
{
public:
    struct Input {
        qint64 sourceBytes = 0;
        int    nbFiles     = 0;      //!< files in the post (the files of the folders included)
        int    nbItems     = 0;      //!< what the person chose (files and folders)
        bool   compress    = false;
        uint   rarSizeMB   = 0;      //!< size of a volume in MB (0: not chosen)
        bool   useRarMax   = false;  //!< a maximum number of volumes
        uint   rarMax      = 0;
        bool   par2        = false;
        uint   par2Pct     = 0;
        qint64 articleSize = 716800;
        double speedBps    = 0.;     //!< typical upload speed (0: not known)
        double limitBps    = 0.;     //!< speed limit (0: none)
        qint64 freeBytesTmp = -1;    //!< free space of the temporary folder (-1: not known)
    };

    struct Result {
        qint64 sourceBytes  = 0;
        int    nbFiles      = 0;
        int    nbItems      = 0;
        bool   compress     = false;
        int    nbVolumes    = 0;     //!< archives (0 if no compression)
        qint64 volumeBytes  = 0;     //!< size of an archive (0 if no compression or a single one)
        qint64 par2Bytes    = 0;
        qint64 uploadBytes  = 0;     //!< archives (or files) and par2
        qint64 nbArticles   = 0;
        qint64 tmpNeeded    = 0;     //!< temporary space: the archives and the par2 files
        qint64 tmpFree      = -1;
        bool   lowSpace     = false; //!< tmpFree is known and smaller than what is needed (5 % more, like the check before the post)
        double speedBps     = 0.;    //!< the speed used for the time (0: not known)
        qint64 uploadSec    = -1;    //!< -1: not known
    };

    //! size of the volumes in MB that the compression uses (0: a single archive); the same rule as the post itself
    static uint volumeSizeMB(qint64 sourceBytes, uint rarSizeMB, bool useRarMax, uint rarMax);

    static Result compute(const Input &in);

    //! bytes and number of files of what the person chose (folders are read, with all they contain)
    static void measure(const QFileInfoList &items, qint64 &bytes, int &nbFiles);

    //! text of the preview, one line for each fact (for the window and for --dry_run)
    static QStringList lines(const Result &r);
};

#endif // POSTPREVIEW_H
