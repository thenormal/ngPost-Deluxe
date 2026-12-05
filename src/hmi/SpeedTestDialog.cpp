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
#include "SpeedTestDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QCloseEvent>
#include <QLocale>

SpeedTestDialog::SpeedTestDialog(const NntpServerParams &srv, qint64 articleSize, bool dark, QWidget *parent)
    : QDialog(parent), _srv(srv), _articleSize(articleSize), _dark(dark)
{
    setWindowTitle(tr("Speed test of %1").arg(srv.host));
    resize(620, 520);

    _intro = new QLabel(this);
    _intro->setWordWrap(true);
    QLabel *maxLbl = new QLabel(tr("Maximum connections to try:"), this);
    _maxSB = new QSpinBox(this);
    _maxSB->setRange(1, 100);
    _maxSB->setValue(qMax(1, srv.nbCons));
    _maxSB->setToolTip(tr("Your provider has a limit: going over it, the server refuses the connections (the test stops there)."));
    _startButton = new QPushButton(tr("Start"), this);
    _applyButton = new QPushButton(tr("Apply the advice"), this);
    _applyButton->setEnabled(false);
    QPushButton *closeButton = new QPushButton(tr("Close"), this);
    // the main button is "Start" (always bold, through its name: a button made bold only because it is the default
    // one is measured without the bold and its text can be cut); no other button is the default one
    _startButton->setObjectName("accentButton");
    _startButton->setDefault(true);
    _applyButton->setAutoDefault(false);
    closeButton->setAutoDefault(false);
    _status = new QLabel(this);
    _table = new QTableWidget(0, 2, this);
    _table->setHorizontalHeaderLabels({tr("Connections"), tr("Speed")});
    _table->verticalHeader()->hide();
    _table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    _table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    _latency = new QLabel(this);
    _latency->setWordWrap(true);
    _advice = new QLabel(this);
    _advice->setWordWrap(true);
    QFont f = _advice->font();
    f.setBold(true);
    _advice->setFont(f);

    QHBoxLayout *maxRow = new QHBoxLayout;
    maxRow->addWidget(maxLbl);
    maxRow->addWidget(_maxSB);
    maxRow->addStretch();
    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addWidget(_startButton);
    buttons->addStretch();
    buttons->addWidget(_applyButton);
    buttons->addWidget(closeButton);
    QVBoxLayout *l = new QVBoxLayout(this);
    l->addWidget(_intro);
    l->addLayout(maxRow);
    l->addWidget(_status);
    l->addWidget(_table, 1);
    l->addWidget(_latency);
    l->addWidget(_advice);
    l->addLayout(buttons);

    connect(_maxSB, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) { _updateIntro(); });
    connect(_startButton, &QPushButton::clicked, this, &SpeedTestDialog::onStart);
    connect(closeButton,  &QPushButton::clicked, this, &QDialog::close);
    connect(_applyButton, &QPushButton::clicked, this, [this]() {
        const SpeedTest::Result &res = _test.result();
        emit apply(res.recommendedCons, res.recommendedArticleSize);
        _applyButton->setEnabled(false);
        _applyButton->setText(tr("Applied"));
    });
    connect(&_test, &SpeedTest::stepStarted, this, &SpeedTestDialog::onStepStarted);
    connect(&_test, &SpeedTest::progress,    this, &SpeedTestDialog::onProgress);
    connect(&_test, &SpeedTest::finished,    this, &SpeedTestDialog::onFinished);
    _updateIntro();
}

void SpeedTestDialog::_updateIntro()
{
    _test.setMaxConnections(_maxSB->value());
    QStringList steps;
    for (int k : SpeedTest::stepsUpTo(_maxSB->value()))
        steps << QString::number(k);
    _intro->setText(tr("Articles of random data are posted in %1 (the group made for the tests) with %2 connection(s), "
                       "a few seconds each. At most %3 MB are sent: it counts in your quota if your plan has one.")
                    .arg(SpeedTest::TEST_GROUP).arg(steps.join(", "))
                    .arg(QLocale().toString(_test.maxBytes() / 1048576.)));
}

QString SpeedTestDialog::_speed(double bytesPerSec)
{
    return tr("%1 MB/s").arg(QLocale().toString(bytesPerSec / 1048576., 'f', 2));
}

void SpeedTestDialog::onStart()
{
    if (_test.isRunning())
    {
        _test.abort();
        return;
    }
    _table->setRowCount(0);
    _latency->clear();
    _advice->clear();
    _applyButton->setEnabled(false);
    _applyButton->setText(tr("Apply the advice"));
    _maxSB->setEnabled(false);
    _startButton->setText(tr("Stop"));
    _test.setServer(_srv);
    _test.setArticleSize(_articleSize);
    _updateIntro();
    _test.start();
}

void SpeedTestDialog::onStepStarted(int connections)
{
    _status->setText(tr("Test with %1 connection(s)...").arg(connections));
}

void SpeedTestDialog::onProgress(int connections, qint64, double bytesPerSec)
{
    _status->setText(tr("Test with %1 connection(s): %2").arg(connections).arg(_speed(bytesPerSec)));
}

void SpeedTestDialog::onFinished()
{
    const SpeedTest::Result &res = _test.result();
    _startButton->setText(tr("Start again"));
    _maxSB->setEnabled(true);
    _status->setText(res.aborted ? tr("Test stopped.") : tr("Test finished: %1 MB posted.").arg(QLocale().toString(res.bytesSent / 1048576., 'f', 1)));
    const double best = SpeedTuner::bestSpeed(res.steps);
    _table->setRowCount(res.steps.size());
    for (int i = 0; i < res.steps.size(); ++i)
    {
        const SpeedTuner::Step &s = res.steps.at(i);
        QTableWidgetItem *c = new QTableWidgetItem(QString::number(s.connections));
        QTableWidgetItem *v = new QTableWidgetItem(_speed(s.bytesPerSec));
        c->setTextAlignment(Qt::AlignCenter);
        v->setTextAlignment(Qt::AlignCenter);
        if (s.connections == res.recommendedCons)
        {
            QFont f = v->font();
            f.setBold(true);
            v->setFont(f);
            c->setFont(f);
            v->setForeground(_dark ? QColor("#6ccb5f") : QColor("#107c10"));
        }
        else if (best > 0 && s.bytesPerSec >= best)
            v->setForeground(_dark ? QColor("#6ccb5f") : QColor("#107c10"));
        _table->setItem(i, 0, c);
        _table->setItem(i, 1, v);
    }
    QStringList lat;
    if (res.connectMs >= 0)
        lat << tr("Time to connect: %1 ms, round trip: %2 ms.").arg(qRound(res.connectMs)).arg(QLocale().toString(res.roundTripMs, 'f', 1));
    if (res.limit > 0)
        lat << tr("The server accepted only %1 connection(s): it is the limit of your provider.").arg(res.limit);
    if (!res.errors.isEmpty())
        lat << res.errors.mid(0, 3).join("\n");
    _latency->setText(lat.join("\n"));
    if (res.recommendedCons > 0)
    {
        _advice->setText(tr("Advice: %1 connection(s) (now %2) and Articles of %3 bytes (now %4). "
                            "More connections don't make it faster: %1 reach at least 90 % of the best speed.")
                         .arg(res.recommendedCons).arg(_srv.nbCons).arg(res.recommendedArticleSize).arg(_articleSize));
        _applyButton->setEnabled(res.recommendedCons != _srv.nbCons || res.recommendedArticleSize != _articleSize);
    }
    else
        _advice->setText(tr("No advice: nothing could be posted."));
}

void SpeedTestDialog::closeEvent(QCloseEvent *e)
{
    if (_test.isRunning())
        _test.abort();
    QDialog::closeEvent(e);
}
