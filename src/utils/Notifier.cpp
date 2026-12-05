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

#include "Notifier.h"
#include "SmtpClient.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QTime>
#include <QStringList>
#include <QUrl>

Notifier::Notifier(QObject *parent) :
    QObject(parent), _net(new QNetworkAccessManager(this))
{
}

static QByteArray headerText(const QString &s);

bool Notifier::Settings::hasEmail() const
{
    return !emailHost.trimmed().isEmpty() && !effectiveEmailFrom().isEmpty() && !SmtpClient::splitAddresses(emailTo).isEmpty();
}

bool Notifier::_wanted(State state) const
{
    return state == State::OK ? _settings.onSuccess : _settings.onErrors;
}

QJsonObject Notifier::discordBody(const QString &text)
{
    QJsonObject o;
    o["content"] = text;
    return o;
}

static QString stateText(Notifier::State s)
{
    switch (s)
    {
    case Notifier::State::OK:     return Notifier::tr("finished");
    case Notifier::State::ERRORS: return Notifier::tr("finished with errors");
    case Notifier::State::FAILED: return Notifier::tr("stopped or failed");
    }
    return QString();
}

QString Notifier::message(const QList<Result> &results, const QString &appName, QString *title)
{
    int nbOk = 0, nbErr = 0, nbFail = 0;
    for (const Result &r : results)
    {
        if (r.state == State::OK) ++nbOk;
        else if (r.state == State::ERRORS) ++nbErr;
        else ++nbFail;
    }
    auto describe = [](const Result &r){
        QString line = r.name;
        if (r.state == State::OK)
            line += QString(" - %1, %2, %3").arg(r.size, r.duration, r.speed);
        else if (r.state == State::ERRORS)
            line += " - " + tr("%1 of %2 articles failed").arg(r.nbFailed).arg(r.nbTotal);
        else
            line += " - " + stateText(r.state);
        return line;
    };

    if (results.size() == 1)
    {
        const Result &r = results.first();
        if (title)
            *title = QString("%1: %2").arg(appName, stateText(r.state));
        return describe(r);
    }

    if (title)
        *title = tr("%1: %2 post(s) done").arg(appName).arg(results.size());
    QStringList lines;
    lines << tr("%1 OK, %2 with errors, %3 stopped or failed").arg(nbOk).arg(nbErr).arg(nbFail);
    const int maxLines = 10;
    for (int i = 0; i < results.size() && i < maxLines; ++i)
        lines << "- " + describe(results.at(i));
    if (results.size() > maxLines)
        lines << tr("... and %1 more").arg(results.size() - maxLines);
    return lines.join("\n");
}

void Notifier::jobEnded(const Result &result, bool allDone)
{
    if (!_settings.isActive())
        return;
    if (_settings.allDone)
    {
        _waiting << result;
        if (!allDone)
            return;
        QList<Result> toSend;
        for (const Result &r : _waiting)
            if (_wanted(r.state))
                toSend << r;
        _waiting.clear();
        if (toSend.isEmpty())
            return;
        QString title;
        QString text = message(toSend, _appName, &title);
        _send(title, text, toSend.size() == 1 ? toSend.first().postId : -1);
    }
    else if (_wanted(result.state))
    {
        QString title;
        QString text = message({result}, _appName, &title);
        _send(title, text, result.postId);
    }
}

QString Notifier::sendTest(const QString &appName)
{
    QStringList done;
    const QString title = tr("%1: test").arg(appName), text = tr("This is a test message.");
    if (_settings.tray)
    {
        emit trayMessage(title, text, -1);
        done << tr("system notification");
    }
    if (_settings.hasRemote())
    {
        _send(title, text);
        if (!_settings.discord.isEmpty()) done << "Discord";
        if (_settings.hasTelegram()) done << "Telegram";
        if (!_settings.slack.isEmpty()) done << "Slack";
        if (!_settings.ntfy.isEmpty()) done << "ntfy";
        if (_settings.hasGotify()) done << "Gotify";
        if (_settings.hasPushover()) done << "Pushover";
        if (_settings.hasEmail()) done << tr("email");
        if (!_settings.webhook.isEmpty()) done << "webhook";
    }
    return done.isEmpty() ? tr("No notification channel is set.") : tr("Test message sent: %1 (a failure is written in the log).").arg(done.join(", "));
}

void Notifier::sendAlert(const QString &title, const QString &text)
{
    if (_settings.isActive() && _settings.onErrors)
        _send(title, text);
}

void Notifier::_send(const QString &title, const QString &text, int postId)
{
    if (_settings.tray)
        emit trayMessage(title, text, postId);

    const QString body = title + "\n" + text;
    if (!_settings.discord.isEmpty())
        _post("Discord", QUrl(_settings.discord), QJsonDocument(discordBody(body)).toJson(QJsonDocument::Compact));
    if (!_settings.webhook.isEmpty())
    {
        QJsonObject o;
        o["title"] = title;
        o["text"]  = text;
        _post("webhook", QUrl(_settings.webhook), QJsonDocument(o).toJson(QJsonDocument::Compact));
    }
    if (!_settings.slack.isEmpty())
    {
        QJsonObject o;
        o["text"] = body;
        _post("Slack", QUrl(_settings.slack), QJsonDocument(o).toJson(QJsonDocument::Compact));
    }
    if (!_settings.ntfy.isEmpty())
    {
        QList<QPair<QByteArray, QByteArray>> headers;
        headers << qMakePair(QByteArray("Title"), headerText(title));
        if (!_settings.ntfyToken.isEmpty())
            headers << qMakePair(QByteArray("Authorization"), "Bearer " + _settings.ntfyToken.toUtf8());
        _post("ntfy", QUrl(_settings.ntfy), text.toUtf8(), "text/plain; charset=utf-8", headers);
    }
    if (_settings.hasGotify())
    {
        QString base = _settings.gotifyUrl.trimmed();
        while (base.endsWith('/'))
            base.chop(1);
        QJsonObject o;
        o["title"]    = title;
        o["message"]  = text;
        o["priority"] = 5;
        _post("Gotify", QUrl(base + "/message"), QJsonDocument(o).toJson(QJsonDocument::Compact), "application/json",
              {qMakePair(QByteArray("X-Gotify-Key"), _settings.gotifyToken.toUtf8())});
    }
    if (_settings.hasPushover())
    {
        QString base = qEnvironmentVariable("NGPOST_PUSHOVER_API");
        if (base.isEmpty())
            base = "https://api.pushover.net";
        QJsonObject o;
        o["token"]   = _settings.pushoverToken;
        o["user"]    = _settings.pushoverUser;
        o["title"]   = title;
        o["message"] = text;
        _post("Pushover", QUrl(base + "/1/messages.json"), QJsonDocument(o).toJson(QJsonDocument::Compact));
    }
    if (_settings.hasEmail())
        _sendEmail(title, text);
    if (_settings.hasTelegram())
    {
        QString base = qEnvironmentVariable("NGPOST_TELEGRAM_API");
        if (base.isEmpty())
            base = "https://api.telegram.org";
        QJsonObject o;
        o["chat_id"] = _settings.telegramChat;
        o["text"]    = body;
        _post("Telegram", QUrl(QString("%1/bot%2/sendMessage").arg(base, _settings.telegramToken)),
              QJsonDocument(o).toJson(QJsonDocument::Compact));
    }
}

//! a header can only have ASCII: another text is sent as an encoded word
static QByteArray headerText(const QString &s)
{
    bool ascii = true;
    for (const QChar &c : s)
        if (c.unicode() > 126 || c.unicode() < 32)
            ascii = false;
    return ascii ? s.toLatin1() : "=?UTF-8?B?" + s.toUtf8().toBase64() + "?=";
}

void Notifier::_failed(const QString &channel, const QString &why)
{
    emit log(tr("Notification (%1) not sent: %2").arg(channel, why));
    ++_nbFailed;
    _lastFailure = QString("%1: %2 (%3)").arg(channel, why, QTime::currentTime().toString("HH:mm:ss"));
}

void Notifier::_sendEmail(const QString &title, const QString &text)
{
    SmtpClient::Config c;
    c.host     = _settings.emailHost.trimmed();
    c.port     = _settings.emailPort;
    c.security = SmtpClient::securityFromString(_settings.emailSecurity);
    c.user     = _settings.emailUser;
    c.pass     = _settings.emailPass;
    c.from     = _settings.effectiveEmailFrom();
    c.to       = SmtpClient::splitAddresses(_settings.emailTo);
    SmtpClient *smtp = new SmtpClient(this);
    ++_pending;
    ++_nbSent;
    connect(smtp, &SmtpClient::finished, this, [this, smtp](bool ok, const QString &error){
        if (!ok)
            _failed(tr("email"), error);
        smtp->deleteLater();
        if (--_pending <= 0)
        {
            _pending = 0;
            emit allSent();
        }
    });
    smtp->send(c, title, text);
}

void Notifier::_post(const QString &channel, const QUrl &url, const QByteArray &json, const QByteArray &contentType,
                     const QList<QPair<QByteArray, QByteArray>> &headers)
{
    if (!url.isValid() || (url.scheme() != "https" && url.scheme() != "http"))
    {
        emit log(tr("Notification (%1) not sent: the address is not valid").arg(channel));
        ++_nbFailed;
        _lastFailure = QString("%1: the address is not valid (%2)").arg(channel, QTime::currentTime().toString("HH:mm:ss"));
        return;
    }
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, contentType);
    for (const auto &h : headers)
        req.setRawHeader(h.first, h.second);
    QNetworkReply *reply = _net->post(req, json);
    reply->setProperty("channel", channel);
    ++_pending;
    ++_nbSent;
    connect(reply, &QNetworkReply::finished, this, &Notifier::_onReplyFinished);
    QTimer::singleShot(10000, reply, [reply](){ if (reply->isRunning()) reply->abort(); }); // never wait more than 10 s
}

void Notifier::_onReplyFinished()
{
    QNetworkReply *reply = static_cast<QNetworkReply*>(sender());
    const QString channel = reply->property("channel").toString();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    // the address and the token are secrets: only the kind of error is written, never reply->errorString() (it has the address)
    if (reply->error() != QNetworkReply::NoError)
    {
        ++_nbFailed;
        _lastFailure = QString("%1: %2 (%3)").arg(channel, status ? QString("the server answered %1").arg(status) : QString("no answer from the server"),
                                                  QTime::currentTime().toString("HH:mm:ss"));
        if (status)
            emit log(tr("Notification (%1) failed: the server answered %2").arg(channel).arg(status));
        else
            emit log(tr("Notification (%1) failed: no answer from the server").arg(channel));
    }
    reply->deleteLater();
    if (--_pending <= 0)
    {
        _pending = 0;
        emit allSent();
    }
}
