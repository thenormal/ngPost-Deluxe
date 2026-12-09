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


#ifndef SFVFILE_H
#define SFVFILE_H

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QString>
#include <atomic>
#include <functional>

/*!
 * \brief SFV check file ("Simple File Verification"): one line "name CRC32" for each file, `;` for comments.
 * It tells the person who downloaded the files if each file is the same as the one that was posted.
 * (It does not repair anything: that is the job of the par2 files.)
 * No access to the program state: easy to test.
 */
class SfvFile
{
public:
    struct Entry {
        QString name;     //!< name of the file (without folder)
        quint32 crc = 0;
    };

    //! text of the SFV file (UTF-8, lines ended by CRLF, like the other programs)
    static QByteArray build(const QList<Entry> &entries, const QString &generator, const QDateTime &date);

    //! entries of an SFV file: the comments, the empty lines and the lines without a valid CRC32 are skipped
    //! (their number is given in `skipped`). The last word of a line is the CRC32, the rest is the name.
    static QList<Entry> parse(const QByteArray &data, int *skipped = nullptr);

    //! CRC32 of a file, read by blocks. `cancel` is checked between two blocks, `progress` gets the bytes read so far.
    //! \return false if the file can't be read, or if it was cancelled (see `cancel`)
    static bool fileCrc(const QString &path, quint32 &crc, const std::atomic_bool *cancel = nullptr,
                        const std::function<void(qint64)> &progress = {});

    //! 8 hexadecimal digits, in capital letters
    static QString crcText(quint32 crc);
};

#endif // SFVFILE_H
