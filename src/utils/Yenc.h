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

#ifndef YENC_H
#define YENC_H
#include <QtGlobal>
#include <QString>
#include "PureStaticClass.h"

//! yEnc encoding and CRC32 of the Articles, done by rapidyenc (src/3rdparty/rapidyenc):
//! it uses the fastest instructions of the CPU (SSE2, AVX2, AVX-512, NEON...),
//! chosen when the program starts, and the generic code on the other CPUs.
//! Lines of 128 characters, with the escapes of the yEnc 1.3 specification
//! (also a space or tab at the start or at the end of any line, and a dot at the start of a line).
class Yenc : public PureStaticClass
{
public:
    //! size that encbuffer must have to encode dataSize bytes (final '\0' included)
    static qint64 maxEncodedSize(qint64 dataSize);

    //! encodes data in encbuffer (at least maxEncodedSize(dataSize) bytes), followed by a '\0'
    //! and gives the CRC32 of data
    //! \return the size written in encbuffer, the final '\0' included
    static qint64 encode(const char data[], qint64 dataSize, uchar encbuffer[], quint32 &crc32);

    //! CRC32 of data (`init`: CRC32 of what comes before, to go on from a previous block)
    static quint32 crc32(const char data[], qint64 dataSize, quint32 init = 0);

    //! instructions used by the CPU for the encoding and the CRC32 (for the diagnostic report)
    static QString kernels();

    static constexpr int LINE_SIZE = 128;

private:
    static void _init();
};

#endif // YENC_H
