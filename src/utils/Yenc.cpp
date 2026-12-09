//========================================================================
//
// Copyright (C) 2020 Matthieu Bruel <Matthieu.Bruel@gmail.com>
// This file is a part of ngPost : https://github.com/mbruel/ngPost
// Copyright (C) 2015-2018 David Emanuel Santiago and NewsUP contributors
// Code derived from NewsUP project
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

#include "Yenc.h"
#include "rapidyenc.h"

void Yenc::_init()
{
    // rapidyenc_*_init() are not thread safe: a static local is initialised only once, by the first thread
    static const bool done = (rapidyenc_encode_init(), rapidyenc_crc_init(), true);
    Q_UNUSED(done)
}

qint64 Yenc::maxEncodedSize(qint64 dataSize)
{
    return static_cast<qint64>(rapidyenc_encode_max_length(static_cast<size_t>(dataSize), LINE_SIZE)) + 1;
}

qint64 Yenc::encode(const char data[], qint64 dataSize, uchar encbuffer[], quint32 &crc32)
{
    _init();
    int column = 0;
    size_t size = rapidyenc_encode_ex(LINE_SIZE, &column, data, encbuffer, static_cast<size_t>(dataSize), 1);
    encbuffer[size] = '\0';
    crc32 = rapidyenc_crc(data, static_cast<size_t>(dataSize), 0);
    return static_cast<qint64>(size) + 1;
}

quint32 Yenc::crc32(const char data[], qint64 dataSize, quint32 init)
{
    _init();
    return rapidyenc_crc(data, static_cast<size_t>(dataSize), init);
}

static QString kernelName(int kernel)
{
    switch (kernel)
    {
    case RYKERN_GENERIC: return "generic";
    case RYKERN_SSE2:    return "SSE2";
    case RYKERN_SSSE3:   return "SSSE3";
    case RYKERN_AVX:     return "AVX";
    case RYKERN_AVX2:    return "AVX2";
    case RYKERN_VBMI2:   return "AVX-512 VBMI2";
    case RYKERN_NEON:    return "NEON";
    case RYKERN_RVV:     return "RVV";
    case RYKERN_PCLMUL:  return "PCLMUL";
    case RYKERN_VPCLMUL: return "VPCLMUL";
    case RYKERN_ARMCRC:  return "ARM CRC";
    case RYKERN_ARMPMULL:return "ARM PMULL";
    case RYKERN_ZBC:     return "Zbc";
    default: return QString("0x%1").arg(kernel, 0, 16);
    }
}

QString Yenc::kernels()
{
    _init();
    return QString("yEnc %1, CRC32 %2").arg(kernelName(rapidyenc_encode_kernel()))
            .arg(kernelName(rapidyenc_crc_kernel()));
}
