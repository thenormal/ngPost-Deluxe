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

#include "HistoryWidget.h"
#include "StatsWidget.h"
#include <QStackedWidget>
#include <QScrollArea>
#include <QButtonGroup>
#include "NgPost.h"
#include "utils/Diagnostics.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QTextStream>
#include <QMenu>
#include <QToolTip>
#include <QCursor>
#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QUrl>
#include <QFileDialog>
#include <QSaveFile>
#include <QMessageBox>
#include <QRegularExpression>
#include <QDirIterator>
#include <QProgressDialog>
#include <QEventLoop>
#include "ArticleChecker.h"
#include "NzbCheck.h"
#include "utils/NzbPassword.h"
#include <QHash>
#include "NzbCheckDialog.h"
#include <QMimeData>
#include <QDragEnterEvent>
#include <QDropEvent>
#include "utils/NfoWriter.h"
#include <algorithm>

static const int sSortRole  = Qt::UserRole + 1;
static const int sEntryRole = Qt::UserRole + 2;
static const QString sHiddenPass = QString(8, QChar(0x2022)); // ••••••••

//! table item sorted on a value (date, bytes, speed...) instead of its text
class SortItem : public QTableWidgetItem
{
public:
    SortItem(const QString &text, const QVariant &sortValue) : QTableWidgetItem(text)
    {
        setData(sSortRole, sortValue);
        setFlags(flags() & ~Qt::ItemIsEditable);
    }
    bool operator<(const QTableWidgetItem &other) const override
    {
        QVariant a = data(sSortRole), b = other.data(sSortRole);
        if (a.type() == QVariant::DateTime)
            return a.toDateTime() < b.toDateTime();
        if (a.type() == QVariant::String)
            return QString::localeAwareCompare(a.toString(), b.toString()) < 0;
        return a.toDouble() < b.toDouble();
    }
};

HistoryWidget::HistoryWidget(NgPost *ngPost, QWidget *parent) :
    QWidget(parent),
    _ngPost(ngPost),
    _entries(),
    _showPasswords(false)
{
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 18, 24, 18);
    root->setSpacing(4);

    _title = new QLabel(this);
    _title->setObjectName("pageTitle");
    _subtitle = new QLabel(this);
    _subtitle->setObjectName("pageSubtitle");
    _subtitle->setTextInteractionFlags(Qt::TextSelectableByMouse);
    root->addWidget(_title);
    root->addWidget(_subtitle);
    root->addSpacing(8);

    _warning = new QLabel(this);
    _warning->setObjectName("infoBanner");
    _warning->setWordWrap(true);
    root->addWidget(_warning);
    root->addSpacing(8);

    // List | Statistics
    QHBoxLayout *viewRow = new QHBoxLayout();
    viewRow->setSpacing(0);
    QButtonGroup *viewGroup = new QButtonGroup(this);
    for (int i = 0; i < 2; ++i)
    {
        _viewButtons[i] = new QPushButton(this);
        _viewButtons[i]->setObjectName("modeButton");
        _viewButtons[i]->setCheckable(true);
        _viewButtons[i]->setCursor(Qt::PointingHandCursor);
        _viewButtons[i]->setMinimumHeight(34);
        _viewButtons[i]->setMinimumWidth(150);
        viewGroup->addButton(_viewButtons[i], i);
        viewRow->addWidget(_viewButtons[i]);
    }
    viewRow->addStretch();
    _viewButtons[0]->setChecked(true);
    root->addLayout(viewRow);
    root->addSpacing(8);

    _views = new QStackedWidget(this);
    QWidget *listPage = new QWidget(_views);
    QVBoxLayout *listLayout = new QVBoxLayout(listPage);
    listLayout->setContentsMargins(0, 0, 0, 0);
    listLayout->setSpacing(4);

    // tool bar: search, period, passwords, export, open the file
    QHBoxLayout *bar = new QHBoxLayout();
    bar->setSpacing(8);
    _search = new QLineEdit(this);
    _search->setClearButtonEnabled(true);
    _search->setMinimumWidth(220);
    _period = new QComboBox(this);
    _period->addItems({QString(), QString(), QString(), QString()});
    _passButton = new QPushButton(this);
    _passButton->setCheckable(true);
    _passButton->setIcon(QIcon(":/icons/eye.png"));
    _exportButton = new QPushButton(this);
    _openButton   = new QPushButton(this);
    _checkNzbButton = new QPushButton(this);
    bar->addWidget(_search, 1);
    bar->addWidget(_period);
    bar->addStretch();
    bar->addWidget(_passButton);
    bar->addWidget(_exportButton);
    bar->addWidget(_openButton);
    bar->addWidget(_checkNzbButton);
    listLayout->addLayout(bar);
    listLayout->addSpacing(6);

    _summary = new QLabel(this);
    _summary->setObjectName("cardTitle");
    listLayout->addWidget(_summary);
    listLayout->addSpacing(4);

    _table = new QTableWidget(0, NB_COLUMNS, this);
    _table->setSelectionBehavior(QAbstractItemView::SelectRows);
    _table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    _table->setAlternatingRowColors(true);
    _table->setShowGrid(false);
    _table->setWordWrap(false);
    _table->verticalHeader()->hide();
    _table->verticalHeader()->setDefaultSectionSize(30);
    _table->horizontalHeader()->setHighlightSections(false);
    _table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    _table->horizontalHeader()->setStretchLastSection(true);
    _table->setContextMenuPolicy(Qt::CustomContextMenu);
    _table->setSortingEnabled(true);
    _table->sortByColumn(COL_DATE, Qt::DescendingOrder);
    listLayout->addWidget(_table, 1);
    _views->addWidget(listPage);

    _stats = new StatsWidget(_ngPost, _views);
    QScrollArea *statsScroll = new QScrollArea(_views);
    statsScroll->setWidgetResizable(true);
    statsScroll->setFrameShape(QFrame::NoFrame);
    statsScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    statsScroll->setWidget(_stats);
    _views->addWidget(statsScroll);
    root->addWidget(_views, 1);
    for (int i = 0; i < 2; ++i)
        connect(_viewButtons[i], &QAbstractButton::clicked, this, [this, i](){
            _views->setCurrentIndex(i);
            _warning->setVisible(i == 0); // the passwords are only in the list
        });

    _emptyLbl = new QLabel(_table->viewport());
    _emptyLbl->setObjectName("hint");
    _emptyLbl->setAlignment(Qt::AlignCenter);
    _emptyLbl->setWordWrap(true);

    connect(_search, &QLineEdit::textChanged, this, &HistoryWidget::onFilter);
    connect(_period, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &HistoryWidget::onFilter);
    connect(_passButton,   &QAbstractButton::toggled, this, &HistoryWidget::onShowPasswords);
    connect(_exportButton, &QAbstractButton::clicked, this, &HistoryWidget::onExport);
    connect(_openButton,   &QAbstractButton::clicked, this, &HistoryWidget::onOpenFile);
    connect(_checkNzbButton, &QAbstractButton::clicked, this, [this]() { onCheckNzb(); });
    setAcceptDrops(true); // an NZB dropped on the page is checked
    connect(_table, &QWidget::customContextMenuRequested, this, &HistoryWidget::onContextMenu);
    connect(_table, &QTableWidget::cellDoubleClicked, this, [this](int row, int col){
        if (col == COL_PASS)
            if (const Entry *e = _entryAt(row))
                _copyPassword(*e);
    });

    retranslate();
}

void HistoryWidget::retranslate()
{
    _title->setText(tr("History"));
    _viewButtons[0]->setText(tr("List"));
    _viewButtons[1]->setText(tr("Statistics"));
    _stats->retranslate();
    _warning->setText(tr("<b>Keep this file private:</b> the history also records the <b>password of each archive</b> "
                         "in clear text, so you can always open your releases again. It stays on this computer "
                         "and is never sent anywhere, but anyone using this computer can read it. "
                         "You can turn the history off in the Settings."));
    _search->setPlaceholderText(tr("Search a name, an archive, a group..."));
    _period->setItemText(0, tr("All"));
    _period->setItemText(1, tr("Today"));
    _period->setItemText(2, tr("Last 7 days"));
    _period->setItemText(3, tr("Last 30 days"));
    _passButton->setText(_showPasswords ? tr("Hide passwords") : tr("Show passwords"));
    _exportButton->setText(tr("Export..."));
    _exportButton->setToolTip(tr("Save the uploads shown in the list in a CSV file"));
    _openButton->setText(tr("Open the file"));
    _openButton->setToolTip(tr("Open the history file with the default program (Excel...)"));
    _checkNzbButton->setText(tr("Check an NZB..."));
    _checkNzbButton->setToolTip(tr("See how much of any NZB is still on the servers (you can also drop an NZB file on this page)"));
    _table->setHorizontalHeaderLabels({tr("Date"), tr("Name"), tr("Size"), tr("Speed"), tr("Status"), tr("Verified"), tr("Last check"), tr("Files"),
                                       tr("Duration"), tr("Archive"), tr("Password"), tr("Groups"), tr("Poster"), tr("NZB sent")});
    _table->setToolTip(tr("Right click for more actions, double click on a password to copy it"));
    reload();
}

double HistoryWidget::parseSize(const QString &str)
{
    static const QRegularExpression re("([0-9]+(?:[.,][0-9]+)?)\\s*([kKMGT]?)B", QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatch m = re.match(str);
    if (!m.hasMatch())
        return 0;
    double val = m.captured(1).replace(',', '.').toDouble();
    QString unit = m.captured(2).toUpper();
    if (unit == "K") val *= 1024.;
    else if (unit == "M") val *= 1024.*1024.;
    else if (unit == "G") val *= 1024.*1024.*1024.;
    else if (unit == "T") val *= 1024.*1024.*1024.*1024.;
    return val;
}

double HistoryWidget::parseSpeed(const QString &str)
{
    return parseSize(str); // same format followed by "/s"
}

// the date format of the history changed over the versions:
// old ngPost lines use "dd/MM/yyyy hh:mm", the recent ones "yyyy/MM/dd hh:mm:ss"
static QDateTime parseDate(const QString &str)
{
    static const QStringList formats = {
        "yyyy/MM/dd hh:mm:ss", "yyyy/MM/dd hh:mm",
        "dd/MM/yyyy hh:mm:ss", "dd/MM/yyyy hh:mm",
        "yyyy-MM-dd hh:mm:ss", "yyyy-MM-dd hh:mm",
        "dd-MM-yyyy hh:mm:ss", "dd-MM-yyyy hh:mm",
        "dd.MM.yyyy hh:mm:ss", "dd.MM.yyyy hh:mm",
        "MM/dd/yyyy hh:mm:ss", "MM/dd/yyyy hh:mm"
    };
    for (const QString &fmt : formats)
    {
        QDateTime date = QDateTime::fromString(str, fmt);
        if (date.isValid())
            return date;
    }
    return QDateTime::fromString(str, Qt::ISODate);
}

void HistoryWidget::showSearch(const QString &text)
{
    _viewButtons[0]->click();
    _period->setCurrentIndex(0); // all the periods
    _search->setText(text);
    _search->setFocus();
}

//! the password written in the NZB of a post (the History of the posts without archive made before 1.7.3 has none).
//! Kept while the file doesn't change: the History is read again at each reload.
static QString _passwordOfNzb(const QString &nzbPath)
{
    struct Cached { QDateTime modified; qint64 size = -1; QString pass; };
    static QHash<QString, Cached> cache;
    const QFileInfo fi(nzbPath);
    if (!fi.isFile())
        return QString();
    Cached &c = cache[nzbPath];
    if (c.size != fi.size() || c.modified != fi.lastModified())
    {
        c.size     = fi.size();
        c.modified = fi.lastModified();
        c.pass     = NzbPassword::read(nzbPath);
    }
    return c.pass;
}

QList<HistoryWidget::Entry> HistoryWidget::readEntries(NgPost *ngPost)
{
    QList<Entry> entries;
    const QString path = ngPost->historyFile();
    QFile file(path);
    if (!path.isEmpty() && file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QString sep = ngPost->historyFieldSeparator();
        QTextStream stream(&file);
        stream.setCodec("UTF-8");
        while (!stream.atEnd())
        {
            QString line = stream.readLine();
            if (line.trimmed().isEmpty())
                continue;
            QStringList f = line.split(sep);
            QDateTime date = parseDate(f.value(0).trimmed());
            if (!date.isValid())
                continue; // header line
            Entry e;
            e.date     = date;
            e.name     = f.value(1).trimmed();
            if (e.name.endsWith(".nzb", Qt::CaseInsensitive))
                e.name.chop(4);
            e.size     = f.value(2).trimmed();
            e.bytes    = parseSize(e.size);
            e.speed    = f.value(3).trimmed();
            e.speedBps = parseSpeed(e.speed);
            e.archive  = f.value(4).trimmed();
            e.pass     = f.value(5);
            e.groups   = f.value(6).trimmed();
            e.from     = f.value(7).trimmed();
            e.status   = f.value(8).trimmed();
            bool ok = false;
            int nb = f.value(9).trimmed().toInt(&ok);
            e.nbFiles  = ok ? nb : -1;
            e.duration = f.value(10).trimmed();
            QStringList hms = e.duration.split(':');
            if (hms.size() == 3)
                e.durationSec = hms[0].toLongLong() * 3600 + hms[1].toLongLong() * 60 + hms[2].toLongLong();
            e.nzbPath  = f.value(11).trimmed();
            e.inputSize = f.value(12).trimmed();
            e.servers   = f.value(13).trimmed();
            e.options   = f.value(14).trimmed();
            e.kind      = f.value(15).trimmed();
            e.exactBytes = f.value(16).trimmed();
            e.source     = NgPost::decodeHistoryPaths(f.value(17));
            e.verified   = f.value(18).trimmed();
            e.lastCheck  = QDateTime::fromString(f.value(19).trimmed(), "yyyy/MM/dd hh:mm:ss");
            e.nzbSent    = f.value(NgPost::HISTORY_COL_NZB_SENT).trimmed();
            if (e.pass.isEmpty() && !e.nzbPath.isEmpty())
                e.pass = _passwordOfNzb(QDir::fromNativeSeparators(e.nzbPath)); // posts without archive before 1.7.3
            bool exactOk = false;
            const double exact = e.exactBytes.toDouble(&exactOk);
            if (exactOk && exact > 0)
                e.bytes = exact;
            entries << e;
        }
    }
    return entries;
}

void HistoryWidget::reload()
{
    QString path = _ngPost->historyFile();
    if (path.isEmpty())
        _subtitle->setText(tr("The history is turned off (Settings)."));
    else
        _subtitle->setText(tr("File: %1").arg(QDir::toNativeSeparators(path)));
    _openButton->setEnabled(!path.isEmpty() && QFileInfo::exists(path));
    _entries = readEntries(_ngPost);
    _fillTable();
    _stats->setEntries(_entries, !path.isEmpty());
    emit reloaded();
}

void HistoryWidget::checkAgain(const Entry &entry)
{
    _checkAgain(entry);
}

QList<int> HistoryWidget::_visibleEntries() const
{
    QList<int> res;
    QString search = _search->text().trimmed();
    QDateTime now = QDateTime::currentDateTime();
    QDateTime from;
    switch (_period->currentIndex())
    {
    case 1: from = QDateTime(now.date(), QTime(0, 0)); break;
    case 2: from = now.addDays(-7); break;
    case 3: from = now.addDays(-30); break;
    default: break;
    }
    for (int i = 0; i < _entries.size(); ++i)
    {
        const Entry &e = _entries.at(i);
        if (from.isValid() && e.date < from)
            continue;
        if (!search.isEmpty()
                && !e.name.contains(search, Qt::CaseInsensitive)
                && !e.archive.contains(search, Qt::CaseInsensitive)
                && !e.groups.contains(search, Qt::CaseInsensitive)
                && !e.from.contains(search, Qt::CaseInsensitive)
                && !e.nzbPath.contains(search, Qt::CaseInsensitive))
            continue;
        res << i;
    }
    return res;
}

void HistoryWidget::_fillTable()
{
    int sortColumn = _table->horizontalHeader()->sortIndicatorSection();
    Qt::SortOrder order = _table->horizontalHeader()->sortIndicatorOrder();
    _table->setSortingEnabled(false);
    _table->setRowCount(0);

    QList<int> visible = _visibleEntries();
    double totalBytes = 0, sumSpeed = 0;
    int nbSpeed = 0;
    _table->setRowCount(visible.size());
    int row = 0;
    for (int idx : visible)
    {
        const Entry &e = _entries.at(idx);
        totalBytes += e.bytes;
        if (e.speedBps > 0)
        {
            sumSpeed += e.speedBps;
            ++nbSpeed;
        }

        SortItem *date = new SortItem(e.date.toString("yyyy-MM-dd  hh:mm"), e.date);
        date->setData(sEntryRole, idx);
        _table->setItem(row, COL_DATE, date);
        _table->setItem(row, COL_NAME,  new SortItem(e.name, e.name));
        _table->setItem(row, COL_SIZE,  new SortItem(e.size, e.bytes));
        _table->setItem(row, COL_SPEED, new SortItem(e.speed, e.speedBps));

        QString status = e.status.isEmpty() ? QString("-") :
                         e.status == "OK" ? tr("OK") :
                         e.status.startsWith("ERRORS") ? tr("errors %1").arg(e.status.mid(6).trimmed()) : e.status;
        SortItem *statusItem = new SortItem(status, e.status);
        if (e.status == "OK")
            statusItem->setForeground(_ngPost->isDarkTheme() ? QColor("#6ccb5f") : QColor("#107c10"));
        else if (e.status.startsWith("ERRORS"))
            statusItem->setForeground(_ngPost->isDarkTheme() ? QColor("#ff99a4") : QColor("#c42b1c"));
        _table->setItem(row, COL_STATUS, statusItem);

        SortItem *verifiedItem = new SortItem(_verifiedText(e.verified), e.verified);
        const bool dark = _ngPost->isDarkTheme();
        if (e.verified.startsWith("OK"))
            verifiedItem->setForeground(dark ? QColor("#6ccb5f") : QColor("#107c10"));
        else if (e.verified.startsWith("MISSING"))
            verifiedItem->setForeground(dark ? QColor("#ff99a4") : QColor("#c42b1c"));
        else if (e.verified.startsWith("NOT CHECKED"))
            verifiedItem->setForeground(dark ? QColor("#fce100") : QColor("#9d5d00"));
        _table->setItem(row, COL_VERIFIED, verifiedItem);
        _table->setItem(row, COL_LAST_CHECK, new SortItem(e.lastCheck.isValid() ? e.lastCheck.toString("yyyy-MM-dd  hh:mm") : QString("-"),
                                                          e.lastCheck));

        _table->setItem(row, COL_FILES, new SortItem(e.nbFiles >= 0 ? QString::number(e.nbFiles) : QString("-"), e.nbFiles));
        _table->setItem(row, COL_DURATION, new SortItem(e.duration.isEmpty() ? QString("-") : e.duration, e.durationSec));
        _table->setItem(row, COL_ARCHIVE, new SortItem(e.archive, e.archive));
        QString pass = e.pass.isEmpty() ? QString("-") : (_showPasswords ? e.pass : sHiddenPass);
        SortItem *passItem = new SortItem(pass, e.pass);
        if (e.pass.isEmpty())
            passItem->setForeground(_ngPost->isDarkTheme() ? QColor("#8a8a8a") : QColor("#767676"));
        _table->setItem(row, COL_PASS, passItem);
        _table->setItem(row, COL_GROUPS, new SortItem(e.groups, e.groups));
        _table->setItem(row, COL_FROM,   new SortItem(e.from, e.from));
        {
            const bool dk = _ngPost->isDarkTheme();
            SortItem *sentItem = new SortItem(e.nzbSent.isEmpty() ? QString("-") : e.nzbSent == "OK" ? tr("OK")
                                              : e.nzbSent == "FAILED" ? tr("failed") : tr("not sent"), e.nzbSent);
            if (e.nzbSent == "OK")
                sentItem->setForeground(dk ? QColor("#6ccb5f") : QColor("#107c10"));
            else if (e.nzbSent == "FAILED")
                sentItem->setForeground(dk ? QColor("#ff99a4") : QColor("#c42b1c"));
            else if (e.nzbSent == "NOT SENT")
                sentItem->setForeground(dk ? QColor("#fce100") : QColor("#9d5d00"));
            _table->setItem(row, COL_NZB_SENT, sentItem);
        }
        for (int col = 0; col < NB_COLUMNS; ++col)
            if (QTableWidgetItem *item = _table->item(row, col))
                item->setToolTip(col != COL_PASS ? item->text()
                                 : e.pass.isEmpty() ? tr("This post has no password")
                                 : _showPasswords ? item->text() : tr("Double click to copy the password"));
        ++row;
    }

    _table->setSortingEnabled(true);
    _table->sortByColumn(sortColumn, order);
    // their content changes after the checks: they follow it
    _table->resizeColumnToContents(COL_VERIFIED);
    _table->resizeColumnToContents(COL_LAST_CHECK);

    static bool firstFill = true;
    if (firstFill && !visible.isEmpty())
    {
        _table->resizeColumnsToContents();
        if (_table->columnWidth(COL_NAME) > 320)
            _table->setColumnWidth(COL_NAME, 320);
        if (_table->columnWidth(COL_PASS) < 90)
            _table->setColumnWidth(COL_PASS, 90);
        firstFill = false;
    }

    if (visible.isEmpty())
        _summary->setText(tr("No upload"));
    else
        _summary->setText(tr("%1 upload(s)  ·  total %2  ·  average speed %3").arg(visible.size())
                          .arg(Diagnostics::humanSize(static_cast<qint64>(totalBytes)))
                          .arg(nbSpeed ? Diagnostics::humanSize(static_cast<qint64>(sumSpeed / nbSpeed)) + "/s" : QString("-")));

    // message in the middle of the table when it's empty
    QString empty;
    if (_ngPost->historyFile().isEmpty())
        empty = tr("The history is turned off.\nTurn it on in the Settings to record your uploads.");
    else if (_entries.isEmpty())
        empty = tr("No upload recorded yet.\nEach finished post will appear here.");
    else if (visible.isEmpty())
        empty = tr("No upload matches the search.");
    _emptyLbl->setText(empty);
    _emptyLbl->setVisible(!empty.isEmpty());
    _emptyLbl->setGeometry(0, 0, _table->viewport()->width(), qMax(120, _table->viewport()->height()));
}

const HistoryWidget::Entry *HistoryWidget::_entryAt(int row) const
{
    QTableWidgetItem *item = _table->item(row, COL_DATE);
    if (!item)
        return nullptr;
    int idx = item->data(sEntryRole).toInt();
    return idx >= 0 && idx < _entries.size() ? &_entries.at(idx) : nullptr;
}

QString HistoryWidget::_verifiedText(const QString &verified) const
{
    static const QRegularExpression re("^([A-Z ]+?)\\s*(?:\\((.*)\\))?$");
    QRegularExpressionMatch m = re.match(verified);
    if (verified.isEmpty() || !m.hasMatch())
        return verified.isEmpty() ? QString("-") : verified;
    const QString key = m.captured(1), detail = m.captured(2);
    if (key == "OK")
    {
        static const QRegularExpression again("^(\\d+) posted again$");
        QRegularExpressionMatch a = again.match(detail);
        return a.hasMatch() ? tr("OK (%1 posted again)").arg(a.captured(1)) : tr("OK");
    }
    if (key == "MISSING")
        return tr("%1 missing").arg(detail);
    if (key == "NOT CHECKED")
        return tr("%1 not checked").arg(detail);
    return verified;
}

void HistoryWidget::refreshColors()
{
    _fillTable();
}

void HistoryWidget::onFilter()
{
    _fillTable();
}

void HistoryWidget::onShowPasswords(bool show)
{
    _showPasswords = show;
    _passButton->setText(_showPasswords ? tr("Hide passwords") : tr("Show passwords"));
    _fillTable();
    if (!show)
        return;
    // nothing changes when no post shown has a password: say why, else the button seems to do nothing
    bool anyPass = false;
    for (int row = 0; row < _table->rowCount() && !anyPass; ++row)
        if (const Entry *e = _entryAt(row))
            anyPass = !e->pass.isEmpty();
    if (anyPass)
    {   // the column is far on the right: on a small window it can be out of sight
        const int top = qMax(0, _table->rowAt(0));
        if (QTableWidgetItem *item = _table->item(top, COL_PASS))
            _table->scrollToItem(item, QAbstractItemView::EnsureVisible);
    }
    else
        _flash(_passButton, _table->rowCount() ? tr("None of the posts shown has a password.\n"
                                                    "A post has one when it is posted with \"Password\" (usually with an archive).")
                                               : tr("No post is shown."));
}

void HistoryWidget::_flash(QWidget *near, const QString &text)
{
    QPoint pos = near ? near->mapToGlobal(QPoint(0, near->height())) : QCursor::pos();
    QToolTip::showText(pos, text, near ? near : this);
}

void HistoryWidget::_copyPassword(const Entry &entry)
{
    if (entry.pass.isEmpty())
    {
        QToolTip::showText(QCursor::pos(), tr("This post has no password"), _table);
        return;
    }
    QApplication::clipboard()->setText(entry.pass);
    QToolTip::showText(QCursor::pos(), tr("Password copied to the clipboard"), _table);
}

void HistoryWidget::onContextMenu(const QPoint &pos)
{
    int row = _table->rowAt(pos.y());
    const Entry *e = _entryAt(row);
    if (!e)
        return;
    Entry entry = *e; // copy: the table can be reloaded while the menu is open
    // the lines selected that can be checked (the NZB is there): "Check again" is for all of them when the line clicked is one of them
    QList<Entry> toCheck;
    {
        const QModelIndexList rows = _table->selectionModel()->selectedRows();
        bool clickedIsSelected = false;
        QList<int> sorted;
        for (const QModelIndex &idx : rows)
        {
            sorted << idx.row();
            clickedIsSelected = clickedIsSelected || idx.row() == row;
        }
        std::sort(sorted.begin(), sorted.end()); // in the order of the table
        if (clickedIsSelected && sorted.size() > 1)
            for (int r : sorted)
                if (const Entry *se = _entryAt(r))
                    if (QFileInfo(QDir::fromNativeSeparators(se->nzbPath)).isFile())
                        toCheck << *se;
    }
    QMenu menu(this);
    QAction *copyPass = menu.addAction(entry.pass.isEmpty() ? tr("Copy the password (this post has none)") : tr("Copy the password"));
    copyPass->setEnabled(!entry.pass.isEmpty());
    QAction *copyName    = menu.addAction(tr("Copy the name"));
    QAction *copyArchive = menu.addAction(tr("Copy the archive name"));
    copyArchive->setEnabled(!entry.archive.isEmpty());
    menu.addSeparator();
    QAction *openFolder = menu.addAction(tr("Open the NZB folder"));
    menu.addSeparator();
    QAction *actPostAgain = menu.addAction(tr("Post again"));
    actPostAgain->setEnabled(!entry.source.isEmpty());
    QAction *nfoAgain = menu.addAction(tr("Write the NFO file again"));
    QAction *sendAgain = menu.addAction(tr("Send the NZB again"));
    sendAgain->setToolTip(tr("Send the NZB file to the places chosen in Settings > NZB files > After the post"));
    sendAgain->setEnabled(QFileInfo(QDir::fromNativeSeparators(entry.nzbPath)).isFile() && _ngPost->afterPostSettings().hasDestination());
    const bool checkMany = toCheck.size() > 1;
    QAction *checkAgain = menu.addAction(checkMany ? tr("Check again (%1 selected posts)").arg(toCheck.size()) : tr("Check again"));
    checkAgain->setToolTip(tr("Ask the server whether all the Articles of the NZB are still there"));
    checkAgain->setEnabled(QFileInfo(QDir::fromNativeSeparators(entry.nzbPath)).isFile());
    nfoAgain->setEnabled(!entry.source.isEmpty() && !entry.nzbPath.isEmpty());
    if (entry.source.isEmpty())
    {
        const QString why = tr("Posts made before version 1.6 don't remember their files");
        actPostAgain->setToolTip(why);
        nfoAgain->setToolTip(why);
    }

    QAction *res = menu.exec(_table->viewport()->mapToGlobal(pos));
    if (res == copyPass)
        _copyPassword(entry);
    else if (res == copyName)
        QApplication::clipboard()->setText(entry.name);
    else if (res == copyArchive)
        QApplication::clipboard()->setText(entry.archive);
    else if (res == actPostAgain)
    {
        QStringList missing;
        for (const QString &p : entry.source)
            if (!QFileInfo::exists(p))
                missing << QDir::toNativeSeparators(p);
        if (!missing.isEmpty())
        {
            QMessageBox::warning(this, tr("Post again"),
                                 tr("These files or folders are not there any more:\n\n%1").arg(missing.join("\n")));
            return;
        }
        emit postAgain(entry.source);
    }
    else if (res == nfoAgain)
        _writeNfoAgain(entry);
    else if (res == checkAgain)
    {
        if (checkMany)
            _checkMany(toCheck);
        else
            _checkAgain(entry);
    }
    else if (res == sendAgain)
    {
        const int nb = _ngPost->resendNzb(QDir::fromNativeSeparators(entry.nzbPath), entry.date.toString("yyyy/MM/dd hh:mm:ss"));
        if (nb <= 0)
            QMessageBox::warning(this, tr("Send the NZB again"), tr("Nothing to send: choose where the NZB goes in Settings > NZB files > After the post."));
    }
    else if (res == openFolder)
    {
        QString folder;
        if (!entry.nzbPath.isEmpty())
            folder = QFileInfo(QDir::fromNativeSeparators(entry.nzbPath)).absolutePath();
        if (folder.isEmpty() || !QFileInfo(folder).isDir())
            folder = _ngPost->nzbPath().isEmpty() ? QString() : QFileInfo(_ngPost->nzbPath()).absolutePath();
        if (!folder.isEmpty() && QFileInfo(folder).isDir())
            QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
        else
            QMessageBox::information(this, tr("NZB folder"), tr("The folder of this NZB was not found."));
    }
}

//! rebuilds the NFO file of an entry from what the history knows, next to its NZB, with the style chosen now
void HistoryWidget::_writeNfoAgain(const Entry &entry)
{
    const QString nzb = QDir::fromNativeSeparators(entry.nzbPath);
    if (!QFileInfo(nzb).absoluteDir().exists())
    {
        QMessageBox::warning(this, tr("Write the NFO file again"), tr("The folder of this NZB was not found."));
        return;
    }
    NfoWriter::NfoInfo info;
    info.postName   = QFileInfo(nzb).completeBaseName();
    info.appName    = _ngPost->appName();
    info.appVersion = NgPost::versionLabel();
    info.date       = entry.date;
    QStringList missing;
    for (const QString &p : entry.source)
    {
        QFileInfo fi(p);
        if (!fi.exists())
        {
            missing << QDir::toNativeSeparators(p);
            continue;
        }
        if (fi.isDir())
        {
            QDir base(fi.absoluteFilePath());
            QDirIterator it(base.absolutePath(), QDir::Files|QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
            QList<NfoWriter::File> found;
            while (it.hasNext())
            {
                it.next();
                found.append({fi.fileName() + "/" + base.relativeFilePath(it.filePath()), it.fileInfo().size()});
            }
            std::sort(found.begin(), found.end(), [](const NfoWriter::File &a, const NfoWriter::File &b){ return a.name < b.name; });
            info.files += found;
        }
        else
            info.files.append({fi.fileName(), fi.size()});
    }
    if (!missing.isEmpty())
    {
        QMessageBox::warning(this, tr("Write the NFO file again"),
                             tr("These files or folders are not there any more:\n\n%1").arg(missing.join("\n")));
        return;
    }
    const QStringList opts = entry.options.split('+', QString::SkipEmptyParts);
    info.compressed = opts.contains("compress");
    info.archiveFormat = QFileInfo(_ngPost->_rarPath).completeBaseName().toLower().startsWith("7z") ? "7z" : "RAR";
    for (const QString &o : opts)
        if (o.startsWith("par2:"))
        {
            info.par2    = true;
            info.par2Pct = o.mid(5).toUInt();
        }
    info.uploadedSize = static_cast<qint64>(entry.bytes);
    if (_ngPost->_nfoPassword && opts.contains("password"))
        info.password = entry.pass;
    info.freeText = _ngPost->_nfoText;
    info.style    = NfoWriter::styleFromKey(_ngPost->_nfoStyle);
    info.ascii    = _ngPost->_nfoAscii;
    info.banner   = _ngPost->_nfoBanner;
    info.credit   = _ngPost->_nfoCredit;

    QFileInfo nzbInfo(nzb);
    QSaveFile file(QString("%1/%2.nfo").arg(nzbInfo.absolutePath(), nzbInfo.completeBaseName()));
    if (file.open(QIODevice::WriteOnly) && file.write(NfoWriter::encode(NfoWriter::build(info))) >= 0 && file.commit())
        QMessageBox::information(this, tr("Write the NFO file again"),
                                 tr("NFO file written: %1").arg(QDir::toNativeSeparators(QFileInfo(file.fileName()).absoluteFilePath())));
    else
        QMessageBox::warning(this, tr("Write the NFO file again"), tr("Couldn't write the NFO file"));
}

//! asks the servers (the ones marked "use to verify", else the enabled ones) for every Article of the NZB of a line
//! and writes the result in the column "verified" of the line. Nothing is shown here but in the dialog given:
//! the caller says the result (alone for one post, in a summary for several).
//! \a many: the dialog follows several posts (its bar counts the posts, the label says where the check is)
HistoryWidget::CheckOutcome HistoryWidget::_runCheck(const Entry &entry, QProgressDialog &progress, bool many, const QString &where)
{
    CheckOutcome out;
    const QString nzb = QDir::fromNativeSeparators(entry.nzbPath);
    QStringList ids;
    int missingInNzb = 0;
    QString error;
    if (!NzbCheck::readNzb(nzb, ids, missingInNzb, error))
    {
        out.text = error;
        return out; // Failed
    }
    if (ids.isEmpty())
    {
        out.text = tr("This NZB has no Article.");
        return out; // Failed
    }
    ArticleChecker checker;
    checker.setServers(NzbCheck::checkServers(_ngPost->_nntpServers));
    checker.setDebug(_ngPost->debugMode());
    if (!checker.hasServers())
    {
        out.text  = tr("There is no server to ask: add one in Servers.");
        out.fatal = true; // no use to try the other posts
        return out;
    }
    const QString asking = tr("Asking %1 for %2 Articles...").arg(checker.serverNames()).arg(ids.size());
    progress.setLabelText(where.isEmpty() ? asking : where + "\n" + asking);
    QEventLoop loop;
    connect(&checker, &ArticleChecker::progress, &progress, [&progress, many, &where, &asking](int done, int total, int) {
        if (many)
            progress.setLabelText(where + "\n" + asking + QString("  %1 / %2").arg(done).arg(total));
        else
        {
            progress.setMaximum(total);
            progress.setValue(qMin(done, total - 1)); // the dialog closes itself at the maximum: it is closed at the end
        }
    });
    connect(&progress, &QProgressDialog::canceled, &checker, &ArticleChecker::abort);
    connect(&checker, &ArticleChecker::finished, &loop, &QEventLoop::quit);
    checker.start(ids);
    if (checker.isRunning())
        loop.exec();
    disconnect(&progress, &QProgressDialog::canceled, &checker, &ArticleChecker::abort);

    const ArticleChecker::Result &res = checker.result();
    const int total = res.total + missingInNzb;
    const int nbMissing = res.missing.size() + missingInNzb;
    QString verified, text;
    if (nbMissing)
    {
        out.kind = CheckOutcome::Missing;
        verified = QString("MISSING (%1/%2)").arg(nbMissing).arg(total);
        text = tr("%1 Article(s) on %2 are missing on the server.").arg(nbMissing).arg(total);
        if (!entry.source.isEmpty())
            text += "\n" + tr("If the files are still there, \"Post again\" makes a new post.");
    }
    else if (!res.unchecked.isEmpty())
    {
        out.kind = res.aborted ? CheckOutcome::Stopped : CheckOutcome::NotChecked;
        verified = QString("NOT CHECKED (%1/%2)").arg(res.unchecked.size()).arg(total);
        text = res.aborted ? tr("Check stopped: %1 Article(s) on %2 not checked.").arg(res.unchecked.size()).arg(total)
                           : tr("%1 Article(s) on %2 could not be checked.").arg(res.unchecked.size()).arg(total);
    }
    else
    {
        out.kind = CheckOutcome::Ok;
        verified = "OK";
        text = tr("The %1 Articles are on the server.").arg(total);
    }
    if (!res.missing.isEmpty() && !res.unchecked.isEmpty())
        text += "\n" + tr("%1 more Article(s) could not be checked.").arg(res.unchecked.size());
    if (!res.errors.isEmpty())
        text += "\n\n" + res.errors.mid(0, 5).join("\n");
    out.text = text;

    // a check stopped by the user doesn't change the history
    if (!res.aborted)
        _ngPost->setHistoryCheck(nzb, entry.date.toString("yyyy/MM/dd hh:mm:ss"), verified,
                                 QDateTime::currentDateTime().toString("yyyy/MM/dd hh:mm:ss"));
    return out;
}

//! one post: the result is said at once
void HistoryWidget::_checkAgain(const Entry &entry)
{
    QProgressDialog progress(QString(), tr("Stop"), 0, 100, this);
    progress.setWindowTitle(tr("Check again"));
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    progress.setValue(0);
    const CheckOutcome out = _runCheck(entry, progress, false, QString());
    progress.reset();
    if (out.kind == CheckOutcome::Failed || out.kind == CheckOutcome::Missing)
        QMessageBox::warning(this, tr("Check again"), out.text);
    else
        QMessageBox::information(this, tr("Check again"), out.text);
    if (out.kind != CheckOutcome::Failed)
        reload();
}

//! several posts (selected lines): one after the other, one progress window ("Post 3 of 20", Stop),
//! the result of each one in its column "verified" and one summary at the end
void HistoryWidget::_checkMany(const QList<Entry> &entries)
{
    const int nb = entries.size();
    QProgressDialog progress(QString(), tr("Stop"), 0, nb, this);
    progress.setWindowTitle(tr("Check again"));
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    progress.setAutoClose(false);
    progress.setAutoReset(false);
    progress.setValue(0);

    int ok = 0, missing = 0, notChecked = 0, failed = 0, done = 0;
    bool stopped = false;
    QStringList problems; // the posts that are not OK: "name: what"
    QString fatal;
    for (const Entry &entry : entries)
    {
        if (progress.wasCanceled())
        {
            stopped = true;
            break;
        }
        const QString where = tr("Post %1 of %2: %3").arg(done + 1).arg(nb).arg(entry.name);
        const CheckOutcome out = _runCheck(entry, progress, true, where);
        if (out.fatal)
        {
            fatal = out.text;
            break;
        }
        if (out.kind == CheckOutcome::Stopped || progress.wasCanceled())
        {
            stopped = true; // the post stopped is not counted: its line is not changed
            break;
        }
        ++done;
        progress.setValue(done);
        switch (out.kind)
        {
        case CheckOutcome::Ok:         ++ok; break;
        case CheckOutcome::Missing:    ++missing;    problems << QString("%1: %2").arg(entry.name, out.text.section('\n', 0, 0)); break;
        case CheckOutcome::NotChecked: ++notChecked; problems << QString("%1: %2").arg(entry.name, out.text.section('\n', 0, 0)); break;
        default:                       ++failed;     problems << QString("%1: %2").arg(entry.name, out.text.section('\n', 0, 0)); break;
        }
    }
    progress.reset();

    QString text = tr("%1 posts checked on %2.").arg(done).arg(nb);
    if (stopped)
        text += " " + tr("Check stopped.");
    text += "\n\n" + tr("OK: %1").arg(ok);
    if (missing)
        text += "\n" + tr("With missing Articles: %1").arg(missing);
    if (notChecked)
        text += "\n" + tr("Not fully checked: %1").arg(notChecked);
    if (failed)
        text += "\n" + tr("Not checked (NZB not readable): %1").arg(failed);
    if (!fatal.isEmpty())
        text += "\n\n" + fatal;
    if (!problems.isEmpty())
    {
        const int maxShown = 10;
        text += "\n\n" + problems.mid(0, maxShown).join("\n");
        if (problems.size() > maxShown)
            text += "\n" + tr("... and %1 more.").arg(problems.size() - maxShown);
        text += "\n\n" + tr("The result of each post is in the column \"Verified\".");
    }
    if (missing || failed || !fatal.isEmpty())
        QMessageBox::warning(this, tr("Check again"), text);
    else
        QMessageBox::information(this, tr("Check again"), text);
    reload();
}

void HistoryWidget::onCheckNzb(const QString &path)
{
    NzbCheckDialog *dlg = new NzbCheckDialog(_ngPost, this);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->show();
    if (!path.isEmpty())
        dlg->setNzb(path);
}

void HistoryWidget::dragEnterEvent(QDragEnterEvent *e)
{
    for (const QUrl &url : e->mimeData()->urls())
        if (url.isLocalFile() && url.toLocalFile().endsWith(".nzb", Qt::CaseInsensitive))
        {
            e->acceptProposedAction();
            return;
        }
}

void HistoryWidget::dropEvent(QDropEvent *e)
{
    for (const QUrl &url : e->mimeData()->urls())
        if (url.isLocalFile() && url.toLocalFile().endsWith(".nzb", Qt::CaseInsensitive))
            onCheckNzb(url.toLocalFile());
}

void HistoryWidget::onExport()
{
    QString path = QFileDialog::getSaveFileName(this, tr("Export the history"),
                                                QDir::home().absoluteFilePath("ngPost_history_export.csv"),
                                                tr("CSV files (*.csv)"));
    if (path.isEmpty())
        return;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QMessageBox::warning(this, tr("Export the history"), tr("Can't write the file %1").arg(path));
        return;
    }
    QString sep = _ngPost->historyFieldSeparator();
    QTextStream stream(&file);
    stream.setCodec("UTF-8");
    stream << NgPost::historyHeader().join(sep) << "\n";
    for (int row = 0; row < _table->rowCount(); ++row) // in the order shown
    {
        const Entry *e = _entryAt(row);
        if (!e)
            continue;
        stream << e->date.toString("yyyy/MM/dd hh:mm:ss") << sep << e->name << sep << e->size << sep << e->speed
               << sep << e->archive << sep << e->pass << sep << e->groups << sep << e->from << sep << e->status
               << sep << (e->nbFiles >= 0 ? QString::number(e->nbFiles) : QString()) << sep << e->duration
               << sep << e->nzbPath << sep << e->inputSize
               << sep << e->servers << sep << e->options << sep << e->kind << sep << e->exactBytes
               << sep << NgPost::encodeHistoryPaths(e->source, sep) << sep << e->verified
               << sep << (e->lastCheck.isValid() ? e->lastCheck.toString("yyyy/MM/dd hh:mm:ss") : QString())
               << sep << e->nzbSent << "\n";
    }
    stream.flush();
    if (!file.commit())
        QMessageBox::warning(this, tr("Export the history"), tr("Can't write the file %1").arg(path));
}

void HistoryWidget::onOpenFile()
{
    QString path = _ngPost->historyFile();
    if (!path.isEmpty() && QFileInfo::exists(path))
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absoluteFilePath()));
}
