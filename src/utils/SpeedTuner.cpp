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
#include "SpeedTuner.h"
#include <cmath>

double SpeedTuner::bestSpeed(const QList<Step> &steps)
{
    double best = 0;
    for (const Step &s : steps)
        best = qMax(best, s.bytesPerSec);
    return best;
}

int SpeedTuner::recommendConnections(const QList<Step> &steps)
{
    const double best = bestSpeed(steps);
    if (best <= 0)
        return 0;
    int nb = 0;
    for (const Step &s : steps)
        if (s.connections > 0 && s.bytesPerSec >= GOOD_ENOUGH * best && (nb == 0 || s.connections < nb))
            nb = s.connections;
    return nb;
}

qint64 SpeedTuner::recommendArticleSize(double bytesPerSecPerCon, double roundTripMs, qint64 current)
{
    if (bytesPerSecPerCon <= 0 || roundTripMs < 0)
        return current > 0 ? current : DEFAULT_ARTICLE;
    // sending S bytes takes S/speed; waiting for the server takes ROUND_TRIPS * rtt:
    // waiting / (sending + waiting) <= MAX_WAITING_SHARE  <=>  S >= speed * ROUND_TRIPS * rtt * (1 - share) / share
    const double rtt = roundTripMs / 1000.;
    const double needed = bytesPerSecPerCon * ROUND_TRIPS * rtt * (1. - MAX_WAITING_SHARE) / MAX_WAITING_SHARE;
    qint64 size = qMax<qint64>(DEFAULT_ARTICLE, static_cast<qint64>(std::ceil(needed / 1024.)) * 1024);
    size = qMin(size, MAX_ARTICLE);
    // the current size is kept when it is already enough (and not over the limit)
    if (current >= size && current <= MAX_ARTICLE)
        return current;
    return size;
}
