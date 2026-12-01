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
//
//========================================================================
#ifndef SPEEDTUNER_H
#define SPEEDTUNER_H

#include <QList>
#include <QtGlobal>

/*!
 * \brief From the measures of a speed test (speed for each number of connections, latency), the number of
 * connections and the Article size to use. Pure logic (no network): it is tested alone.
 */
class SpeedTuner
{
public:
    struct Step {
        int    connections = 0;
        double bytesPerSec = 0;   //!< Articles accepted by the server, per second
    };

    static constexpr double GOOD_ENOUGH        = 0.9;     //!< fewer connections are enough at 90 % of the best speed
    static constexpr qint64 DEFAULT_ARTICLE    = 716800;  //!< the usual size (700 KiB)
    static constexpr qint64 MAX_ARTICLE        = 921600;  //!< 900 KiB: yEnc encoded it stays under 1 MB, the limit of some providers
    static constexpr double ROUND_TRIPS        = 2.;      //!< for each Article: POST => 340, then the Article => 240
    static constexpr double MAX_WAITING_SHARE  = 0.05;    //!< time lost waiting for the server, per Article

    //! the smallest number of connections that reaches GOOD_ENOUGH of the best speed (0 without measure)
    static int recommendConnections(const QList<Step> &steps);
    //! the best speed measured
    static double bestSpeed(const QList<Step> &steps);
    /*!
     * \brief the Article size that keeps the waiting for the server (2 round trips per Article) under
     * MAX_WAITING_SHARE of the time, for a connection that sends \a bytesPerSecPerCon with a round trip of \a roundTripMs.
     * Never smaller than DEFAULT_ARTICLE (it brings nothing), never bigger than MAX_ARTICLE; \a current is kept when
     * it is already in that range and big enough.
     */
    static qint64 recommendArticleSize(double bytesPerSecPerCon, double roundTripMs, qint64 current);
};

#endif // SPEEDTUNER_H
