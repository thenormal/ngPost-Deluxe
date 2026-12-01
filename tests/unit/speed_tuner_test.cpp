// unit test of SpeedTuner: prints FAIL lines and returns the number of failures
#include "SpeedTuner.h"
#include <cstdio>
#include <utility>
#include <initializer_list>

static int failures = 0;
static void check(bool cond, const char *what)
{
    if (!cond)
    {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

static QList<SpeedTuner::Step> L(std::initializer_list<std::pair<int, double>> values)
{
    QList<SpeedTuner::Step> out;
    for (const auto &v : values)
    {
        SpeedTuner::Step s;
        s.connections = v.first;
        s.bytesPerSec = v.second;
        out << s;
    }
    return out;
}

int main()
{
    // the speed grows until 4 connections, then stays: 4 is enough (8 brings less than 10 %)
    QList<SpeedTuner::Step> steps = L({{1, 10e6}, {2, 19e6}, {4, 36e6}, {8, 38e6}, {16, 37e6}});
    check(SpeedTuner::bestSpeed(steps) == 38e6, "best speed");
    check(SpeedTuner::recommendConnections(steps) == 4, "4 connections are enough");
    // the line is full with 1 connection
    check(SpeedTuner::recommendConnections(L({{1, 50e6}, {2, 51e6}, {4, 50e6}})) == 1, "1 connection is enough");
    // the speed falls with too many connections: the best one wins
    check(SpeedTuner::recommendConnections(L({{1, 5e6}, {2, 10e6}, {4, 20e6}, {8, 12e6}})) == 4, "fewer connections when the speed falls");
    check(SpeedTuner::recommendConnections(L({})) == 0, "no measure");
    check(SpeedTuner::recommendConnections(L({{2, 0}})) == 0, "nothing posted");

    // low latency: the usual size
    check(SpeedTuner::recommendArticleSize(1e6, 10, 716800) == 716800, "low latency keeps 700 KiB");
    // never smaller than the usual size, even if a smaller one is set
    check(SpeedTuner::recommendArticleSize(1e6, 5, 400000) == SpeedTuner::DEFAULT_ARTICLE, "a small size grows to 700 KiB");
    // high latency and fast connections: bigger, up to the limit
    check(SpeedTuner::recommendArticleSize(5e6, 150, 716800) == SpeedTuner::MAX_ARTICLE, "high latency: 900 KiB");
    // in between: 1 MB/s, 20 ms => 1e6 * 2 * 0.02 * 19 = 760000 bytes, rounded to the KiB
    qint64 mid = SpeedTuner::recommendArticleSize(1e6, 20, 716800);
    check(mid == 760832, "760 KB for 1 MB/s and 20 ms");
    // a current size that is already big enough is kept
    check(SpeedTuner::recommendArticleSize(1e6, 20, 800000) == 800000, "a big enough size is kept");
    // a current size over the limit comes back to the limit
    check(SpeedTuner::recommendArticleSize(5e6, 150, 2000000) == SpeedTuner::MAX_ARTICLE, "over the limit");
    // no measure: the current size
    check(SpeedTuner::recommendArticleSize(0, 20, 750000) == 750000, "no measure keeps the size");

    std::printf("%d failure(s)\n", failures);
    return failures;
}
