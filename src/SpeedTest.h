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
#ifndef SPEEDTEST_H
#define SPEEDTEST_H

#include <QObject>
#include <QElapsedTimer>
#include <QTimer>
#include <QSet>
#include <QVector>
#include <QByteArray>
#include <QAbstractSocket>
#include <QSslError>
#include "nntp/NntpServerParams.h"
#include "utils/SpeedTuner.h"

class QTcpSocket;
class SpeedTest;

//! one connection of the speed test: logs in, then posts Articles of random data one after the other
class SpeedTestCon : public QObject
{
    Q_OBJECT
public:
    SpeedTestCon(SpeedTest *test, const NntpServerParams &srv, int id);
    ~SpeedTestCon() override;
    void start();
    void stop(); //!< closes at once, without signal

signals:
    void ready(SpeedTestCon *con);                        //!< logged in
    void failed(SpeedTestCon *con, const QString &error); //!< could not connect or log in, or lost

private slots:
    void onConnected();
    void onEncrypted();
    void onReadyRead();
    void onError(QAbstractSocket::SocketError);
    void onSslErrors(const QList<QSslError> &errors);

private:
    enum class State { CONNECTING, GREETING, USER, PASS, IDLE, WAIT_340, WAIT_240 };
    void _post();
    void _fail(const QString &error);

    SpeedTest        *_test;
    NntpServerParams  _srv;
    int               _id;
    QTcpSocket       *_socket = nullptr;
    State             _state  = State::CONNECTING;
    QElapsedTimer     _timer;
};

/*!
 * \brief Speed test of a server: posts Articles of random data in alt.binaries.test with 1, 2, 4, 8... connections
 * (up to a maximum), measures the speed of each step, the time to connect and the round trip, and gives the
 * number of connections and the Article size to use (SpeedTuner).
 * A step lasts at most stepMs or stepBytes. A server that refuses connections ends the test at that number.
 */
class SpeedTest : public QObject
{
    Q_OBJECT
public:
    struct Result {
        QList<SpeedTuner::Step> steps;
        double      connectMs = -1;   //!< median time to connect and get the welcome of the server
        double      roundTripMs = -1; //!< median time between POST and the answer 340
        int         limit = 0;        //!< the server refused connections beyond this number (0: no limit seen)
        QStringList errors;
        qint64      bytesSent = 0;
        bool        aborted = false;
        int         recommendedCons = 0;
        qint64      recommendedArticleSize = 0;
    };

    static constexpr const char *TEST_GROUP = "alt.binaries.test";

    explicit SpeedTest(QObject *parent = nullptr);
    ~SpeedTest() override;

    void setServer(const NntpServerParams &srv) { _srv = srv; }
    void setMaxConnections(int nb) { _maxCons = qMax(1, nb); }
    void setArticleSize(qint64 size) { _articleSize = size; }
    static QList<int> stepsUpTo(int maxCons);   //!< 1, 2, 4, 8... and maxCons
    static int    stepMs();                     //!< NGPOST_SPEEDTEST_STEP_MS for the tests, else 5000
    static qint64 stepBytes();                  //!< NGPOST_SPEEDTEST_STEP_BYTES for the tests, else 50 MB
    static int    pauseMs();                    //!< between two steps: the server must see the connections closed (1.5 s)
    //! the most that can be sent (to warn the user)
    qint64 maxBytes() const { return stepBytes() * stepsUpTo(_maxCons).size(); }

    void start();
    void abort();
    bool isRunning() const { return _running; }
    const Result &result() const { return _result; }
    const NntpServerParams &server() const { return _srv; }

    // for the connections
    const QByteArray &article(QByteArray &header); //!< a new header (new Message-ID); returns the body
    void articlePosted(qint64 bytes);
    void roundTrip(double ms) { _rtts << ms; }
    void connectTime(double ms) { _connects << ms; }
    void postError(const QString &error);

signals:
    void stepStarted(int connections);
    void progress(int connections, qint64 bytes, double bytesPerSec);
    void finished();

private slots:
    void onReady(SpeedTestCon *con);
    void onFailed(SpeedTestCon *con, const QString &error);
    void onTick();

private:
    void _startStep();
    void _endStep();
    void _finish();
    void _killConnections();
    static double _median(QVector<double> values);

    NntpServerParams _srv;
    int              _maxCons = 1;
    qint64           _articleSize = SpeedTuner::DEFAULT_ARTICLE;
    QByteArray       _body;
    QList<int>       _steps;
    int              _stepIdx = 0;
    QSet<SpeedTestCon*> _cons;
    int              _nbReady = 0;
    int              _nbFailed = 0;
    QElapsedTimer    _stepTimer;   //!< from the first POST of the step
    qint64           _stepBytes = 0;
    QTimer           _tick;
    QTimer           _loginTimeout;
    QVector<double>  _rtts, _connects;
    bool             _running = false;
    bool             _retried = false;
    int              _runId = 0;      //!< a new start ignores the timers of the run before  //!< the step was tried again after getting fewer connections
    Result           _result;
};

#endif // SPEEDTEST_H
