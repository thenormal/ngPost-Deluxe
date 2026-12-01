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
#include "SpeedTest.h"
#include "NgPost.h"
#include "nntp/Nntp.h"
#include "utils/Yenc.h"
#include <QSslSocket>
#include <QUuid>
#include <QRandomGenerator>
#include <algorithm>

// ------------------------------------------------------------------ one connection

SpeedTestCon::SpeedTestCon(SpeedTest *test, const NntpServerParams &srv, int id)
    : QObject(), _test(test), _srv(srv), _id(id)
{}

SpeedTestCon::~SpeedTestCon()
{
    stop();
}

void SpeedTestCon::start()
{
    _socket = _srv.useSSL ? new QSslSocket(this) : new QTcpSocket(this);
    _socket->setSocketOption(QAbstractSocket::LowDelayOption, 1);
    connect(_socket, &QAbstractSocket::connected, this, &SpeedTestCon::onConnected);
    connect(_socket, &QIODevice::readyRead, this, &SpeedTestCon::onReadyRead);
    connect(_socket, SIGNAL(errorOccurred(QAbstractSocket::SocketError)), this, SLOT(onError(QAbstractSocket::SocketError)));
    _state = State::CONNECTING;
    _timer.start();
    _socket->connectToHost(_srv.host, _srv.port);
}

void SpeedTestCon::stop()
{
    if (_socket)
    {
        disconnect(_socket, nullptr, this, nullptr);
        _socket->abort();
        _socket->deleteLater();
        _socket = nullptr;
    }
}

void SpeedTestCon::onConnected()
{
    if (_srv.useSSL)
    {
        QSslSocket *ssl = static_cast<QSslSocket*>(_socket);
        connect(ssl, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(onSslErrors(QList<QSslError>)));
        connect(ssl, &QSslSocket::encrypted, this, &SpeedTestCon::onEncrypted);
        ssl->startClientEncryption();
    }
    else
        onEncrypted();
}

void SpeedTestCon::onEncrypted()
{
    _state = State::GREETING;
}

void SpeedTestCon::_fail(const QString &error)
{
    stop();
    emit failed(this, error);
}

void SpeedTestCon::onError(QAbstractSocket::SocketError)
{
    if (_socket)
        _fail(tr("connection error with %1:%2: %3").arg(_srv.host).arg(_srv.port).arg(_socket->errorString()));
}

void SpeedTestCon::onSslErrors(const QList<QSslError> &errors)
{
    QStringList errs;
    for (const QSslError &e : errors)
        errs << e.errorString();
    _fail(tr("SSL error with %1:%2: %3").arg(_srv.host).arg(_srv.port).arg(errs.join(", ")));
}

void SpeedTestCon::_post()
{
    _state = State::WAIT_340;
    _timer.start();
    _socket->write(Nntp::POST);
}

void SpeedTestCon::onReadyRead()
{
    while (_socket && _socket->canReadLine())
    {
        const QByteArray line = _socket->readLine();
        const int code = line.left(3).toInt();
        switch (_state)
        {
        case State::CONNECTING:
        case State::GREETING:
            if (code != 200 && code != 201)
                return _fail(tr("the server %1 refused the connection: %2").arg(_srv.host).arg(QString(line.trimmed())));
            _test->connectTime(_timer.elapsed());
            if (_srv.user.empty())
            {
                _state = State::IDLE;
                emit ready(this);
                _post();
            }
            else
            {
                _state = State::USER;
                _socket->write(QByteArray(Nntp::AUTHINFO_USER) + _srv.user.c_str() + Nntp::ENDLINE);
            }
            break;
        case State::USER:
            if (code != 381 && code != 281)
                return _fail(tr("the server %1 refused the user: %2").arg(_srv.host).arg(QString(line.trimmed())));
            if (code == 281)
            {
                _state = State::IDLE;
                emit ready(this);
                _post();
                break;
            }
            _state = State::PASS;
            _socket->write(QByteArray(Nntp::AUTHINFO_PASS) + _srv.pass.c_str() + Nntp::ENDLINE);
            break;
        case State::PASS:
            if (code != 281)
                return _fail(tr("the server %1 refused the login: %2").arg(_srv.host).arg(QString(line.trimmed())));
            _state = State::IDLE;
            emit ready(this);
            _post();
            break;
        case State::WAIT_340:
            if (code != 340)
                return _fail(tr("the server %1 doesn't accept the post: %2").arg(_srv.host).arg(QString(line.trimmed())));
            _test->roundTrip(static_cast<double>(_timer.nsecsElapsed()) / 1e6);
            {
                QByteArray header;
                const QByteArray &body = _test->article(header);
                _socket->write(header);
                _socket->write(body);
            }
            _state = State::WAIT_240;
            break;
        case State::WAIT_240:
            if (code == 240)
                _test->articlePosted(0);
            else
                _test->postError(tr("Article refused by %1: %2").arg(_srv.host).arg(QString(line.trimmed())));
            _post();
            break;
        case State::IDLE:
            break;
        }
    }
}

// ------------------------------------------------------------------ the test

SpeedTest::SpeedTest(QObject *parent) : QObject(parent)
{
    _tick.setInterval(100);
    connect(&_tick, &QTimer::timeout, this, &SpeedTest::onTick);
    _loginTimeout.setSingleShot(true);
    connect(&_loginTimeout, &QTimer::timeout, this, [this]() {
        // the connections that are not logged in yet don't count
        if (_running && _nbReady + _nbFailed < _steps.value(_stepIdx))
            _nbFailed = _steps.value(_stepIdx) - _nbReady;
        if (_running && _nbReady == 0)
        {
            _result.errors << tr("No connection could log in to %1").arg(_srv.host);
            _finish();
        }
    });
}

SpeedTest::~SpeedTest()
{
    _killConnections();
}

QList<int> SpeedTest::stepsUpTo(int maxCons)
{
    QList<int> steps;
    for (int k = 1; k < maxCons; k *= 2)
        steps << k;
    steps << qMax(1, maxCons);
    return steps;
}

int SpeedTest::stepMs()
{
    bool ok = false;
    int ms = qEnvironmentVariableIntValue("NGPOST_SPEEDTEST_STEP_MS", &ok);
    return ok && ms > 0 ? ms : 5000;
}

int SpeedTest::pauseMs()
{
    bool ok = false;
    int ms = qEnvironmentVariableIntValue("NGPOST_SPEEDTEST_PAUSE_MS", &ok);
    return ok && ms >= 0 ? ms : 1500;
}

qint64 SpeedTest::stepBytes()
{
    bool ok = false;
    qint64 bytes = qgetenv("NGPOST_SPEEDTEST_STEP_BYTES").toLongLong(&ok);
    return ok && bytes > 0 ? bytes : 50LL * 1024 * 1024;
}

void SpeedTest::start()
{
    _result  = Result();
    _rtts.clear();
    _connects.clear();
    _steps   = stepsUpTo(_maxCons);
    _stepIdx = 0;
    _retried = false;
    ++_runId;
    _running = true;

    // one Article of random data, encoded once (each post gets its own Message-ID and subject)
    QByteArray data(static_cast<int>(_articleSize), '\0');
    QRandomGenerator *rnd = QRandomGenerator::global();
    for (int i = 0; i < data.size(); ++i)
        data[i] = static_cast<char>(rnd->bounded(256));
    quint32 crc32 = 0xFFFFFFFF;
    QByteArray yenc(static_cast<int>(_articleSize * 2 + _articleSize / 32 + 16), '\0');
    Yenc::encode(data.constData(), _articleSize, reinterpret_cast<uchar*>(yenc.data()), crc32);
    const QString name = QUuid::createUuid().toString(QUuid::Id128).left(20);
    _body = QString("=ybegin part=1 total=1 line=128 size=%1 name=%2\r\n=ypart begin=1 end=%1\r\n")
            .arg(_articleSize).arg(name).toLatin1();
    _body += QByteArray(yenc.constData());
    _body += QString("\r\n=yend size=%1 part=1 pcrc32=%2\r\n.\r\n").arg(_articleSize).arg(crc32, 8, 16, QChar('0')).toLatin1();

    _tick.start();
    _startStep();
}

const QByteArray &SpeedTest::article(QByteArray &header)
{
    const QByteArray id = QUuid::createUuid().toByteArray(QUuid::Id128);
    header = QByteArray("From: ") + NgPost::randomStdFrom().c_str() + Nntp::ENDLINE
           + "Newsgroups: " + TEST_GROUP + Nntp::ENDLINE
           + "Subject: " + id + Nntp::ENDLINE
           + "Message-ID: <" + id + "@ngPost>" + Nntp::ENDLINE
           + Nntp::ENDLINE;
    return _body;
}

void SpeedTest::articlePosted(qint64)
{
    if (!_running || !_stepTimer.isValid())
        return;
    _stepBytes        += _articleSize;
    _result.bytesSent += _articleSize;
}

void SpeedTest::postError(const QString &error)
{
    if (!_result.errors.contains(error))
        _result.errors << error;
}

void SpeedTest::_startStep()
{
    const int k = _steps.at(_stepIdx);
    _nbReady = 0;
    _nbFailed = 0;
    _stepBytes = 0;
    _stepTimer.invalidate();
    emit stepStarted(k);
    for (int i = 0; i < k; ++i)
    {
        SpeedTestCon *con = new SpeedTestCon(this, _srv, i + 1);
        connect(con, &SpeedTestCon::ready,  this, &SpeedTest::onReady);
        connect(con, &SpeedTestCon::failed, this, &SpeedTest::onFailed, Qt::QueuedConnection);
        _cons.insert(con);
        con->start();
    }
    _loginTimeout.start(15000);
}

void SpeedTest::onReady(SpeedTestCon *)
{
    ++_nbReady;
    if (!_stepTimer.isValid())
        _stepTimer.start(); // the speed is measured from the first post
}

void SpeedTest::onFailed(SpeedTestCon *con, const QString &error)
{
    if (!_cons.remove(con))
        return;
    con->deleteLater();
    if (!_result.errors.contains(error))
        _result.errors << error;
    if (!_running)
        return;
    if (!_stepTimer.isValid() || _nbReady < _steps.at(_stepIdx))
        ++_nbFailed; // refused at login: maybe the limit of connections of the server
    if (_cons.isEmpty() && _running)
    {
        if (_stepTimer.isValid() && _stepBytes > 0)
            _endStep();
        else
        {   // no connection at all in this step
            if (!_retried && !_result.steps.isEmpty())
            {
                _retried = true;
                const int run = _runId;
                QTimer::singleShot(2 * pauseMs(), this, [this, run]() { if (_running && run == _runId) _startStep(); });
                return;
            }
            if (_result.steps.isEmpty())
                _result.errors << tr("No connection could post on %1").arg(_srv.host);
            else
                _result.limit = _result.steps.last().connections;
            _finish();
        }
    }
}

void SpeedTest::onTick()
{
    if (!_running || !_stepTimer.isValid())
        return;
    if (_stepTimer.elapsed() >= stepMs() || _stepBytes >= stepBytes())
        _endStep();
    else
        emit progress(_steps.at(_stepIdx), _stepBytes, 1000. * _stepBytes / qMax<qint64>(1, _stepTimer.elapsed()));
}

void SpeedTest::_endStep()
{
    _loginTimeout.stop();
    const int k = _steps.at(_stepIdx);
    const double sec = qMax<qint64>(1, _stepTimer.elapsed()) / 1000.;
    SpeedTuner::Step step;
    step.connections = _nbReady;
    step.bytesPerSec = _stepBytes / sec;
    _killConnections();
    // fewer connections than asked: the connections of the step before may still be counted by the server,
    // so the step is tried once more after a longer pause; then it is the limit of the server
    if (_nbReady < k && !_retried)
    {
        _retried = true;
        _stepTimer.invalidate();
        const int run = _runId;
        QTimer::singleShot(2 * pauseMs(), this, [this, run]() { if (_running && run == _runId) _startStep(); });
        return;
    }
    bool known = false;
    for (const SpeedTuner::Step &s : _result.steps)
        known = known || s.connections == step.connections;
    if (_nbReady > 0 && !known)
        _result.steps << step;
    if (_nbReady < k)
    {
        _result.limit = _nbReady;
        _finish();
        return;
    }
    if (++_stepIdx >= _steps.size())
    {
        _finish();
        return;
    }
    _retried = false;
    _stepTimer.invalidate();
    // the server must see the connections closed before the next step
    const int run = _runId;
    QTimer::singleShot(pauseMs(), this, [this, run]() { if (_running && run == _runId) _startStep(); });
}

void SpeedTest::abort()
{
    if (!_running)
        return;
    _result.aborted = true;
    _killConnections();
    _finish();
}

void SpeedTest::_killConnections()
{
    for (SpeedTestCon *con : _cons)
    {
        disconnect(con, nullptr, this, nullptr);
        con->stop();
        con->deleteLater();
    }
    _cons.clear();
}

double SpeedTest::_median(QVector<double> values)
{
    if (values.isEmpty())
        return -1;
    std::sort(values.begin(), values.end());
    return values.at(values.size() / 2);
}

void SpeedTest::_finish()
{
    if (!_running)
        return;
    _running = false;
    _tick.stop();
    _loginTimeout.stop();
    _killConnections();
    _result.connectMs   = _median(_connects);
    _result.roundTripMs = _median(_rtts);
    _result.recommendedCons = SpeedTuner::recommendConnections(_result.steps);
    double perCon = 0;
    for (const SpeedTuner::Step &s : _result.steps)
        if (s.connections == _result.recommendedCons && s.connections > 0)
            perCon = s.bytesPerSec / s.connections;
    _result.recommendedArticleSize = SpeedTuner::recommendArticleSize(perCon, _result.roundTripMs, _articleSize);
    emit finished();
}
