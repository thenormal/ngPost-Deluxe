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
#ifndef SPEEDTESTDIALOG_H
#define SPEEDTESTDIALOG_H

#include <QDialog>
#include "SpeedTest.h"

class QLabel;
class QPushButton;
class QSpinBox;
class QTableWidget;

//! "Speed test" of a server (Servers page): runs SpeedTest and offers to apply its advice
class SpeedTestDialog : public QDialog
{
    Q_OBJECT
public:
    SpeedTestDialog(const NntpServerParams &srv, qint64 articleSize, bool dark, QWidget *parent = nullptr);

signals:
    void apply(int connections, qint64 articleSize); //!< the advice is accepted

protected:
    void closeEvent(QCloseEvent *e) override;

private slots:
    void onStart();
    void onStepStarted(int connections);
    void onProgress(int connections, qint64 bytes, double bytesPerSec);
    void onFinished();

private:
    void _updateIntro();
    static QString _speed(double bytesPerSec);

    NntpServerParams _srv;
    qint64        _articleSize;
    bool          _dark;
    SpeedTest     _test;
    QLabel       *_intro;
    QSpinBox     *_maxSB;
    QPushButton  *_startButton;
    QPushButton  *_applyButton;
    QLabel       *_status;
    QTableWidget *_table;
    QLabel       *_latency;
    QLabel       *_advice;
};

#endif // SPEEDTESTDIALOG_H
