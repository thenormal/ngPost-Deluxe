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

#ifndef GROUPSEARCH_H
#define GROUPSEARCH_H

#include <QObject>
#include <QList>
#include <QString>
#include <QTimer>
#include "nntp/NntpServerParams.h"

class QTcpSocket;

/*!
 * \brief Looks for newsgroups on a server: only the groups that match a part of a name are asked
 * (LIST ACTIVE *text*), the whole list of the server is never downloaded.
 * One search at a time (a new one cancels the previous); answers after a cancel are ignored.
 */
class GroupSearch : public QObject
{
    Q_OBJECT

public:
    struct Group
    {
        QString name;
        qint64  articles = -1; //!< about how many Articles the server has (-1: unknown)
    };

    enum Status {Ok = 0,       //!< the answer is in the list (maybe empty)
                 NotSupported, //!< the server does not accept the command
                 Failed};      //!< can't connect, wrong login, no answer in time...

    static constexpr int sMinLetters = 3;
    static constexpr int sMaxResults = 50;

    explicit GroupSearch(QObject *parent = nullptr);
    ~GroupSearch() override;

    void setTimeout(int ms) { _timeoutMs = ms; }
    void search(const NntpServerParams &server, const QString &text);
    void cancel();
    bool isRunning() const { return _socket != nullptr; }

    //! "*text*" for the server, empty if the text is too short or has strange characters
    static QString pattern(const QString &text);
    //! one line of the answer: "alt.binaries.test 0000123456 0000000001 y"
    static bool parseLine(const QString &line, Group &group);

signals:
    void finished(const QString &text, const QList<GroupSearch::Group> &groups, int status, const QString &message);

private:
    enum class State {Connecting, Greeting, AuthUser, AuthPass, Listing, Reading};

    void _onReadyRead();
    void _onError();
    void _send(const QByteArray &line);
    void _finish(Status status, const QString &message);

    QTcpSocket        *_socket = nullptr;
    NntpServerParams   _server;
    QString            _text;
    State              _state = State::Connecting;
    QList<Group>       _groups;
    QTimer             _timeout;
    int                _timeoutMs = 10000;
};

#endif // GROUPSEARCH_H
