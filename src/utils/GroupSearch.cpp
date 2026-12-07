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

#include "GroupSearch.h"
#include <QCoreApplication>
#include <QRegularExpression>
#include <QSslSocket>
#include <QTcpSocket>

namespace {
inline QString tr(const char *s) { return QCoreApplication::translate("GroupSearch", s); }
}

GroupSearch::GroupSearch(QObject *parent) : QObject(parent)
{
    _timeout.setSingleShot(true);
    connect(&_timeout, &QTimer::timeout, this, [this](){
        _finish(Failed, tr("The server did not answer in time"));
    });
}

GroupSearch::~GroupSearch()
{
    cancel();
}

QString GroupSearch::pattern(const QString &text)
{
    const QString t = text.trimmed().toLower();
    static const QRegularExpression allowed("^[a-z0-9.+_-]+$");
    if (t.size() < sMinLetters || !allowed.match(t).hasMatch())
        return QString();
    return "*" + t + "*";
}

bool GroupSearch::parseLine(const QString &line, Group &group)
{
    const QStringList parts = line.trimmed().split(QRegularExpression("\\s+"), QString::SkipEmptyParts);
    if (parts.isEmpty() || parts[0].contains('*'))
        return false;
    group.name = parts[0];
    group.articles = -1;
    if (parts.size() >= 3)
    {
        bool okHigh = false, okLow = false;
        const qint64 high = parts[1].toLongLong(&okHigh), low = parts[2].toLongLong(&okLow);
        if (okHigh && okLow && high >= low)
            group.articles = high - low + 1;
    }
    return true;
}

void GroupSearch::cancel()
{
    _timeout.stop();
    if (_socket)
    {
        disconnect(_socket, nullptr, this, nullptr);
        _socket->abort();
        _socket->deleteLater();
        _socket = nullptr;
    }
}

void GroupSearch::search(const NntpServerParams &server, const QString &text)
{
    cancel();
    _server = server;
    _text = text;
    _groups.clear();
    _state = State::Connecting;
    if (pattern(text).isEmpty())
    {
        QTimer::singleShot(0, this, [this](){ emit finished(_text, QList<Group>(), Ok, QString()); });
        return;
    }
    if (_server.useSSL)
    {
        QSslSocket *ssl = new QSslSocket(this);
        _socket = ssl;
        connect(ssl, &QSslSocket::encrypted, this, [this](){ _state = State::Greeting; });
        connect(ssl, QOverload<const QList<QSslError> &>::of(&QSslSocket::sslErrors), this, [this](const QList<QSslError> &errors){
            QStringList errs;
            for (const QSslError &e : errors)
                errs << e.errorString();
            _finish(Failed, tr("SSL error with %1:%2: %3").arg(_server.host).arg(_server.port).arg(errs.join(", ")));
        });
        connect(ssl, &QSslSocket::connected, ssl, &QSslSocket::startClientEncryption);
    }
    else
    {
        _socket = new QTcpSocket(this);
        connect(_socket, &QAbstractSocket::connected, this, [this](){ _state = State::Greeting; });
    }
    connect(_socket, &QIODevice::readyRead, this, &GroupSearch::_onReadyRead);
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    connect(_socket, &QAbstractSocket::errorOccurred, this, [this](){ _onError(); });
#else
    connect(_socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error), this, [this](){ _onError(); });
#endif
    connect(_socket, &QAbstractSocket::disconnected, this, [this](){
        if (_socket)
            _finish(Failed, tr("The server closed the connection"));
    });
    _timeout.start(_timeoutMs);
    _socket->connectToHost(_server.host, _server.port);
}

void GroupSearch::_onError()
{
    if (_socket)
        _finish(Failed, tr("Connection error with %1:%2: %3").arg(_server.host).arg(_server.port).arg(_socket->errorString()));
}

void GroupSearch::_send(const QByteArray &line)
{
    _socket->write(line + "\r\n");
}

void GroupSearch::_finish(Status status, const QString &message)
{
    if (!_socket)
        return;
    QTcpSocket *socket = _socket;
    cancel();
    (void)socket;
    emit finished(_text, _groups, status, message);
}

void GroupSearch::_onReadyRead()
{
    while (_socket && _socket->canReadLine())
    {
        const QString line = QString::fromUtf8(_socket->readLine()).trimmed();
        switch (_state)
        {
        case State::Connecting:
        case State::Greeting:
            if (!line.startsWith("200") && !line.startsWith("201"))
            {
                _finish(Failed, tr("Error connecting to the server %1:%2").arg(_server.host).arg(_server.port));
                return;
            }
            if (_server.user.empty())
            {
                _state = State::Listing;
                _send("LIST ACTIVE " + pattern(_text).toUtf8());
            }
            else
            {
                _state = State::AuthUser;
                _send("AUTHINFO USER " + QByteArray::fromStdString(_server.user));
            }
            break;
        case State::AuthUser:
            if (line.startsWith("281")) // accepted without a password
            {
                _state = State::Listing;
                _send("LIST ACTIVE " + pattern(_text).toUtf8());
            }
            else if (line.startsWith("381"))
            {
                _state = State::AuthPass;
                _send("AUTHINFO PASS " + QByteArray::fromStdString(_server.pass));
            }
            else
            {
                _finish(Failed, tr("The server %1:%2 refused the user '%3'").arg(_server.host).arg(_server.port).arg(_server.user.c_str()));
                return;
            }
            break;
        case State::AuthPass:
            if (!line.startsWith("281"))
            {
                _finish(Failed, tr("Authentication refused by the server %1:%2 (user '%3')").arg(_server.host).arg(_server.port).arg(_server.user.c_str()));
                return;
            }
            _state = State::Listing;
            _send("LIST ACTIVE " + pattern(_text).toUtf8());
            break;
        case State::Listing:
            if (line.startsWith("215"))
                _state = State::Reading;
            else if (line.startsWith("5") || line.startsWith("4"))
            {   // 500/501/502/503: the command is not known or not allowed
                _send("QUIT");
                _finish(NotSupported, tr("This server does not allow the search of newsgroups"));
                return;
            }
            else
            {
                _finish(Failed, tr("Unexpected answer of the server: %1").arg(line.left(60)));
                return;
            }
            break;
        case State::Reading:
            if (line == ".")
            {
                _send("QUIT");
                _finish(Ok, QString());
                return;
            }
            {
                Group g;
                if (parseLine(line, g) && _groups.size() < sMaxResults)
                    _groups << g;
            }
            if (_groups.size() >= sMaxResults)
            {   // enough: the rest of the list is not read
                _finish(Ok, QString());
                return;
            }
            break;
        }
    }
}
