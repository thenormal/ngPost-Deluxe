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

#ifndef NZBEDITOR_H
#define NZBEDITOR_H

#include <QString>
#include <QStringList>
#include <QList>
#include <QPair>
#include <QMap>
#include <QSet>

/*!
 * \brief Reads, changes and writes NZB files (no GUI, so it is tested without one): content, title and password,
 * merge, split by number of files or by size, duplicate files.
 * The original file is never touched: the result is always written as a new file.
 */
class NzbEditor
{
public:
    struct Segment
    {
        int     number = 0;
        qint64  bytes  = 0;
        QString id;
    };

    struct File
    {
        QString        poster;
        QString        date;       //!< as written in the NZB (seconds since 1970)
        QString        subject;
        QStringList    groups;
        QList<Segment> segments;

        QString name() const;      //!< the file name inside the subject (between quotes)
        qint64  bytes() const;     //!< sum of the sizes of the Articles
        QString key() const;       //!< name + all the Message-IDs: two files with the same key are the same files
        QString sizeKey() const;   //!< name + number of Articles + size: a file posted twice has the same one
    };

    struct Nzb
    {
        QList<QPair<QString, QString>> meta; //!< <meta type="..."> in the head, in the order of the file
        QList<File>                    files;

        QString  meta_(const QString &type) const;   //!< value of a meta ("" if absent)
        void     setMeta(const QString &type, const QString &value); //!< empty value: the meta is removed
        QString  title() const    { return meta_("title"); }
        QString  password() const { return meta_("password"); }
        int     nbArticles() const;
        qint64  bytes() const;
        QStringList groups() const; //!< all the groups, without doubles
    };

    //! Where the Articles of an NZB are sent in a split: by number of files (> 0) or by maximal size (> 0, bytes), or both
    struct SplitOptions
    {
        int    maxFiles = 0;
        qint64 maxBytes = 0;
    };

    enum class DuplicateMode { Identical, SameNameAndSize };

    static bool read(const QString &path, Nzb &nzb, QString &error);
    static bool write(const Nzb &nzb, const QString &path, QString &error); //!< the "[n/N]" of the subjects are renumbered

    static Nzb merge(const QList<Nzb> &nzbs);                //!< the head of the first one is kept
    static QList<Nzb> split(const Nzb &nzb, const SplitOptions &opt);
    //! groups of indexes of files that are the same: the first of each group is the one to keep
    static QList<QList<int>> duplicates(const Nzb &nzb, DuplicateMode mode);
    static Nzb removeFiles(const Nzb &nzb, const QSet<int> &indexes);

    //! a path next to \a base that does not exist yet: name + suffix + ".nzb" (then "_2", "_3"...)
    static QString freePath(const QString &base, const QString &suffix);
    static QString escapeXml(const QString &text);
};

#endif // NZBEDITOR_H
