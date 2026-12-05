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

#include "NzbCheckDialog.h"
#include "NgPost.h"
#include "ArticleChecker.h"
#include "AvailabilityMonitor.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QProgressBar>
#include <QTableWidget>
#include <QHeaderView>
#include <QFileDialog>
#include <QFileInfo>
#include <QDir>
#include <QMimeData>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QCloseEvent>
#include <QUrl>
#include <QLocale>

NzbCheckDialog::NzbCheckDialog(NgPost *ngPost, QWidget *parent) : QDialog(parent), _ngPost(ngPost)
{
    setWindowTitle(tr("Check an NZB"));
    _baseTitle = windowTitle();
    _tick.setInterval(1000);
    connect(&_tick, &QTimer::timeout, this, &NzbCheckDialog::_updateProgress);
    setAcceptDrops(true);
    resize(760, 480);

    _pathLbl = new QLabel(tr("Choose an NZB file, or drop it on this window."), this);
    _pathLbl->setWordWrap(true);
    _chooseButton = new QPushButton(tr("Choose..."), this);
    _quickCB = new QCheckBox(tr("Quick check: only %1 Articles spread over the whole post").arg(QUICK_SAMPLE), this);
    _quickCB->setToolTip(tr("Much faster for big posts; the percentage is then an estimate."));
    _checkButton = new QPushButton(tr("Check"), this);
    _stopButton  = new QPushButton(tr("Stop"), this);
    _stopButton->setEnabled(false);
    _checkButton->setEnabled(false);
    QPushButton *closeButton = new QPushButton(tr("Close"), this);
    // the main button is "Check" (always bold, through its name: a button made bold only because it is the default
    // one is measured without the bold and its text is cut on some computers); no other button is the default one
    _checkButton->setObjectName("accentButton");
    _checkButton->setDefault(true);
    _chooseButton->setAutoDefault(false);
    _stopButton->setAutoDefault(false);
    closeButton->setAutoDefault(false);
    _progress = new QProgressBar(this);
    _progress->setRange(0, 1);
    _progress->setValue(0);
    _progress->setTextVisible(true);
    _result = new QLabel(this);
    _result->setWordWrap(true);
    QFont f = _result->font();
    f.setBold(true);
    _result->setFont(f);
    _table = new QTableWidget(0, 5, this);
    _table->setHorizontalHeaderLabels({tr("File"), tr("Articles"), tr("Checked"), tr("Missing"), tr("Available")});
    _table->verticalHeader()->hide();
    _table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    _table->setSelectionBehavior(QAbstractItemView::SelectRows);
    _table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    for (int c = 1; c < 5; ++c)
        _table->horizontalHeader()->setSectionResizeMode(c, QHeaderView::ResizeToContents);

    QHBoxLayout *top = new QHBoxLayout;
    top->addWidget(_pathLbl, 1);
    top->addWidget(_chooseButton);
    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addWidget(_quickCB, 1);
    buttons->addWidget(_checkButton);
    buttons->addWidget(_stopButton);
    buttons->addWidget(closeButton);
    QVBoxLayout *l = new QVBoxLayout(this);
    l->addLayout(top);
    l->addLayout(buttons);
    l->addWidget(_progress);
    l->addWidget(_result);
    l->addWidget(_table, 1);

    connect(_chooseButton, &QPushButton::clicked, this, &NzbCheckDialog::onChoose);
    connect(_checkButton,  &QPushButton::clicked, this, &NzbCheckDialog::onCheck);
    connect(_stopButton,   &QPushButton::clicked, this, &NzbCheckDialog::onStop);
    connect(closeButton,   &QPushButton::clicked, this, &QDialog::close);
}

void NzbCheckDialog::onChoose()
{
    QString dir = _path.isEmpty() ? (_ngPost->nzbPath().isEmpty() ? QDir::homePath() : _ngPost->nzbPath()) : QFileInfo(_path).absolutePath();
    QString path = QFileDialog::getOpenFileName(this, tr("Check an NZB"), dir, tr("NZB files (*.nzb)"));
    if (!path.isEmpty())
        setNzb(path);
}

void NzbCheckDialog::setNzb(const QString &path)
{
    if (_checker)
        return; // one check at a time
    _path = path;
    _pathLbl->setText(QDir::toNativeSeparators(path));
    QString error;
    _missing.clear();
    _unchecked.clear();
    _asked.clear();
    if (!NzbCheck::readNzbFiles(path, _files, error))
    {
        _files.clear();
        _result->setText(error);
        _showFiles(false);
        _checkButton->setEnabled(false);
        return;
    }
    _missingInNzb = 0;
    int nb = 0;
    for (const NzbCheck::NzbFile &f : _files)
    {
        nb += f.msgIds.size();
        _missingInNzb += f.missingInNzb;
    }
    _result->setText(tr("%1 file(s), %2 Articles").arg(_files.size()).arg(nb));
    _showFiles(false);
    _checkButton->setEnabled(nb > 0);
    if (nb > 0)
        onCheck();
}

void NzbCheckDialog::onCheck()
{
    if (_checker || _files.isEmpty())
        return;
    QStringList ids;
    for (const NzbCheck::NzbFile &f : _files)
        ids += f.msgIds;
    if (_quickCB->isChecked())
        ids = AvailabilityMonitor::sample(ids, QUICK_SAMPLE);
    _asked.clear();
    for (const QString &id : ids)
        _asked.insert(id);
    _missing.clear();
    _unchecked.clear();

    _checker = new ArticleChecker(this);
    _checker->setServers(NzbCheck::checkServers(_ngPost->_nntpServers));
    _checker->setDebug(_ngPost->debugMode());
    if (!_checker->hasServers())
    {
        delete _checker;
        _checker = nullptr;
        _result->setText(tr("There is no server to ask: add one in Servers."));
        return;
    }
    connect(_checker, &ArticleChecker::progress, this, &NzbCheckDialog::onProgress);
    connect(_checker, &ArticleChecker::finished, this, &NzbCheckDialog::onFinished, Qt::QueuedConnection);
    _checkButton->setEnabled(false);
    _chooseButton->setEnabled(false);
    _quickCB->setEnabled(false);
    _stopButton->setEnabled(true);
    _servers = _checker->serverNames();
    _done    = 0;
    _total   = ids.size();
    _progress->setRange(0, qMax(1, _total));
    _progress->setValue(0);
    _progress->setFormat(tr("%v / %m Articles  (%p %)"));
    _result->setText(tr("Asking %1 for %2 Articles...").arg(_servers).arg(ids.size()));
    _elapsed.start();
    _sinceAnswer.start();
    _tick.start();
    _checker->start(ids);
}

void NzbCheckDialog::onStop()
{
    if (_checker)
        _checker->abort();
}

void NzbCheckDialog::onProgress(int done, int total, int)
{
    _progress->setRange(0, qMax(1, total));
    _progress->setValue(done);
    if (done != _done)
        _sinceAnswer.restart();
    _done  = done;
    _total = total;
    _updateProgress();
}

QString NzbCheckDialog::_duration(qint64 seconds)
{
    if (seconds < 60)
        return tr("%1 s").arg(qMax<qint64>(1, seconds));
    return tr("%1 min %2 s").arg(seconds / 60).arg(seconds % 60, 2, 10, QLatin1Char('0'));
}

void NzbCheckDialog::_resetTitle()
{
    setWindowTitle(_baseTitle);
}

void NzbCheckDialog::_updateProgress()
{
    if (!_checker || _total <= 0)
        return;
    const int percent = static_cast<int>(100. * _done / _total);
    setWindowTitle(QString("%1 - %2 %").arg(_baseTitle).arg(percent));

    QString text = tr("Asking %1: %2 of %3 Articles (%4 %)")
                       .arg(_servers).arg(QLocale().toString(_done)).arg(QLocale().toString(_total)).arg(percent);
    const qint64 secs = _elapsed.elapsed() / 1000;
    if (_done > 0 && _done < _total && secs >= 5)
    {   // the time left: from the speed of the whole check
        const qint64 left = static_cast<qint64>(static_cast<double>(_total - _done) * _elapsed.elapsed() / _done / 1000.);
        text += "\n" + tr("About %1 left.").arg(_duration(left));
    }
    if (_done < _total && _sinceAnswer.elapsed() >= 5000)
        text += "\n" + tr("Waiting for the server (no answer for %1)... The program is not frozen.")
                            .arg(_duration(_sinceAnswer.elapsed() / 1000));
    _result->setText(text);
}

QString NzbCheckDialog::_percent(int found, int total)
{
    if (total <= 0)
        return QString("-");
    return QString("%1 %").arg(QLocale().toString(100. * found / total, 'f', found == total ? 0 : 1));
}

void NzbCheckDialog::onFinished()
{
    ArticleChecker *checker = _checker;
    _checker = nullptr;
    _tick.stop();
    _resetTitle();
    _progress->setFormat("%p %");
    checker->deleteLater();
    const ArticleChecker::Result &res = checker->result();
    for (const QString &id : res.missing)
        _missing.insert(id);
    for (const QString &id : res.unchecked)
        _unchecked.insert(id);

    const int asked   = _asked.size();
    const int checked = asked - _unchecked.size();
    const int missing = _missing.size() + _missingInNzb;
    const int found   = checked - _missing.size();
    QStringList lines;
    lines << tr("%1 available: %2 of %3 Articles checked are missing").arg(_percent(found, checked + _missingInNzb))
             .arg(missing).arg(checked + _missingInNzb);
    if (_missingInNzb)
        lines << tr("%1 Article(s) are not even listed in the NZB.").arg(_missingInNzb);
    if (_quickCB->isChecked())
        lines << tr("Quick check: a sample of the Articles, the percentage is an estimate.");
    if (!_unchecked.isEmpty())
        lines << (res.aborted ? tr("Check stopped: %1 Article(s) not checked.").arg(_unchecked.size())
                              : tr("%1 Article(s) could not be checked.").arg(_unchecked.size()));
    if (!res.errors.isEmpty())
        lines << res.errors.mid(0, 3).join("\n");
    _result->setText(lines.join("\n"));
    _progress->setValue(_progress->maximum());
    _showFiles(true);
    _checkButton->setEnabled(true);
    _chooseButton->setEnabled(true);
    _quickCB->setEnabled(true);
    _stopButton->setEnabled(false);
}

void NzbCheckDialog::_showFiles(bool withResult)
{
    _table->setRowCount(_files.size());
    const bool dark = _ngPost->isDarkTheme();
    for (int row = 0; row < _files.size(); ++row)
    {
        const NzbCheck::NzbFile &f = _files.at(row);
        int asked = 0, missing = f.missingInNzb, unchecked = 0;
        for (const QString &id : f.msgIds)
        {
            if (!_asked.contains(id))
                continue;
            ++asked;
            if (_missing.contains(id))
                ++missing;
            else if (_unchecked.contains(id))
                ++unchecked;
        }
        const int checked = asked - unchecked + f.missingInNzb;
        QTableWidgetItem *name = new QTableWidgetItem(f.name());
        name->setToolTip(f.subject);
        _table->setItem(row, 0, name);
        _table->setItem(row, 1, new QTableWidgetItem(QString::number(f.msgIds.size() + f.missingInNzb)));
        _table->setItem(row, 2, new QTableWidgetItem(withResult ? QString::number(checked) : QString()));
        _table->setItem(row, 3, new QTableWidgetItem(withResult ? QString::number(missing) : QString()));
        QTableWidgetItem *avail = new QTableWidgetItem(withResult ? _percent(checked - missing, checked) : QString());
        if (withResult && checked > 0)
            avail->setForeground(missing == 0 ? (dark ? QColor("#6ccb5f") : QColor("#107c10"))
                                              : (dark ? QColor("#ff99a4") : QColor("#c42b1c")));
        _table->setItem(row, 4, avail);
        for (int c = 1; c < 5; ++c)
            _table->item(row, c)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    }
}

void NzbCheckDialog::dragEnterEvent(QDragEnterEvent *e)
{
    for (const QUrl &url : e->mimeData()->urls())
        if (url.isLocalFile() && url.toLocalFile().endsWith(".nzb", Qt::CaseInsensitive))
        {
            e->acceptProposedAction();
            return;
        }
}

void NzbCheckDialog::dropEvent(QDropEvent *e)
{
    for (const QUrl &url : e->mimeData()->urls())
        if (url.isLocalFile() && url.toLocalFile().endsWith(".nzb", Qt::CaseInsensitive))
        {
            setNzb(url.toLocalFile());
            return;
        }
}

void NzbCheckDialog::closeEvent(QCloseEvent *e)
{
    if (_checker)
        _checker->abort();
    QDialog::closeEvent(e);
}
