//========================================================================
//
// Copyright (C) 2020 Matthieu Bruel <Matthieu.Bruel@gmail.com>
// This file is a part of ngPost : https://github.com/mbruel/ngPost
// ngPost Deluxe fork: https://github.com/thenormal/ngPost-Deluxe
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

#ifndef NFOWRITER_H
#define NFOWRITER_H

#include <QString>
#include <QStringList>
#include <QList>
#include <QDateTime>

/*!
 * \brief Builds the text of the NFO file of a post: name, date, files, how it was prepared
 * (archive, par2), optionally the password, and a free text of the user, in one of the styles
 * (Classic, Clean, Box, Scene, Elegant, Retro). The new styles never go over 80 columns (long names are shortened in the
 * middle); Classic is the format of the versions up to 1.4.
 * No access to the program state: everything comes from NfoInfo, so it is easy to test.
 */
class NfoWriter
{
public:
    enum Style { Classic, Clean, Box, Scene, Elegant, Retro };
    static constexpr Style DEFAULT_STYLE = Scene;

    //! what MediaInfo told about one media file
    struct MediaEntry {
        QString     name;    //!< path relative to the post
        QString     head;    //!< "duration, size" (may be empty)
        QStringList video, audio, subtitles;
    };

    struct File {
        QString name;   //!< path relative to the post (folders are listed file by file)
        qint64  size = 0;
    };

    struct NfoInfo {
        QString        postName;
        QString        appName;
        QString        appVersion;
        QDateTime      date;
        QList<File>    files;          //!< the original files (not the archives)
        bool           hideNames = false; //!< names are obfuscated: no file name is written
        bool           compressed = false;
        QString        archiveFormat;  //!< "RAR" or "7z"
        int            nbVolumes = 0;
        qint64         uploadedSize = 0; //!< size of what is really uploaded (archives and par2)
        bool           par2 = false;
        uint           par2Pct = 0;
        QString        password;       //!< empty = not written
        QString        freeText;
        bool           mediaEnabled = false; //!< "Include media information" is on
        QList<MediaEntry> media;       //!< what MediaInfo read (empty = nothing read)
        Style          style = DEFAULT_STYLE;
        bool           banner = true;  //!< the big banner with the name of the program (off: only the title of the post)
        bool           credit = true;  //!< the name of the program: line at the end, "Posted with" (off: the file doesn't mention it)
        bool           ascii = false;  //!< only ASCII characters (no blocks nor boxes): for old systems and viewers
        int            mediaFiles = 0;     //!< media files in the post
        int            mediaDescribed = 0; //!< files described in \a media
        bool           mediaTimedOut = false; //!< the time limit stopped the reading
    };

    static QString build(const NfoInfo &info);
    static QString humanSize(qint64 bytes);

    static QStringList styleKeys();                  //!< "classic", "clean", "box", "scene", "elegant", "retro"
    static QString     styleKey(Style style);
    static QString     styleName(Style style);       //!< "Classic", "Clean"... (names, not translated)
    static Style       styleFromKey(const QString &key, bool *ok = nullptr);

    //! an example post (the preview in the program and the tests)
    static NfoInfo sample(const QString &appName, const QString &appVersion);

    //! the bytes to write in the file: UTF-8, with a BOM when there are characters out of ASCII (Notepad needs it)
    static QByteArray encode(const QString &text);
};

#endif // NFOWRITER_H
