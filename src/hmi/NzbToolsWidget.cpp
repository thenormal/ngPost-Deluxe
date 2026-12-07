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

#include "NzbToolsWidget.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QMimeData>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QUrl>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>

namespace
{
enum Tab {TAB_CONTENT = 0, TAB_META, TAB_MERGE, TAB_SPLIT, TAB_DUPLICATES};
const qint64 sMB = 1024LL * 1024;
const qint64 sGB = 1024LL * 1024 * 1024;

QTableWidgetItem *cell(const QString &text, Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter)
{
    QTableWidgetItem *it = new QTableWidgetItem(text);
    it->setFlags(it->flags() & ~Qt::ItemIsEditable);
    it->setTextAlignment(align);
    return it;
}
}

NzbToolsWidget::NzbToolsWidget(QWidget *parent) : QWidget(parent)
{
    setAcceptDrops(true);
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 18, 24, 18);
    root->setSpacing(10);
    _title = new QLabel(this);
    _title->setObjectName("pageTitle");
    _subtitle = new QLabel(this);
    _subtitle->setObjectName("pageSubtitle");
    _subtitle->setWordWrap(true);
    root->addWidget(_title);
    root->addWidget(_subtitle);
    root->addSpacing(4);

    // the NZB files
    _listLbl = new QLabel(this);
    _list = new QListWidget(this);
    _list->setMaximumHeight(110);
    _list->setSelectionMode(QAbstractItemView::SingleSelection);
    _chooseButton = new QPushButton(this);
    _chooseButton->setObjectName("accentButton");
    _chooseButton->setCursor(Qt::PointingHandCursor);
    _removeButton = new QPushButton(this);
    _removeButton->setCursor(Qt::PointingHandCursor);
    QHBoxLayout *listRow = new QHBoxLayout();
    listRow->setSpacing(8);
    listRow->addWidget(_list, 1);
    QVBoxLayout *listButtons = new QVBoxLayout();
    listButtons->addWidget(_chooseButton);
    listButtons->addWidget(_removeButton);
    listButtons->addStretch();
    listRow->addLayout(listButtons);
    root->addWidget(_listLbl);
    root->addLayout(listRow);

    _summary = new QLabel(this);
    _summary->setObjectName("hint");
    _summary->setWordWrap(true);
    root->addWidget(_summary);

    _tabs = new QTabWidget(this);
    root->addWidget(_tabs, 1);

    // 1. content
    QWidget *content = new QWidget(_tabs);
    QVBoxLayout *cv = new QVBoxLayout(content);
    cv->setContentsMargins(0, 8, 0, 0);
    _filesTable = new QTableWidget(0, 3, content);
    _filesTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    _filesTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    _filesTable->verticalHeader()->hide();
    _filesTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    cv->addWidget(_filesTable);
    _tabs->addTab(content, QString());

    // 2. title and password
    QWidget *meta = new QWidget(_tabs);
    QVBoxLayout *mv = new QVBoxLayout(meta);
    mv->setContentsMargins(0, 8, 0, 0);
    _metaHint = new QLabel(meta);
    _metaHint->setObjectName("hint");
    _metaHint->setWordWrap(true);
    _titleLbl = new QLabel(meta);
    _passLbl = new QLabel(meta);
    _titleEdit = new QLineEdit(meta);
    _passEdit = new QLineEdit(meta);
    _metaButton = new QPushButton(meta);
    _metaButton->setObjectName("accentButton");
    _metaButton->setCursor(Qt::PointingHandCursor);
    QFormLayout *form = new QFormLayout();
    form->addRow(_titleLbl, _titleEdit);
    form->addRow(_passLbl, _passEdit);
    mv->addWidget(_metaHint);
    mv->addLayout(form);
    mv->addWidget(_metaButton, 0, Qt::AlignLeft);
    mv->addStretch();
    _tabs->addTab(meta, QString());

    // 3. merge
    QWidget *merge = new QWidget(_tabs);
    QVBoxLayout *gv = new QVBoxLayout(merge);
    gv->setContentsMargins(0, 8, 0, 0);
    _mergeHint = new QLabel(merge);
    _mergeHint->setObjectName("hint");
    _mergeHint->setWordWrap(true);
    _mergeNoDupCB = new QCheckBox(merge);
    _mergeNoDupCB->setChecked(true);
    _mergeButton = new QPushButton(merge);
    _mergeButton->setObjectName("accentButton");
    _mergeButton->setCursor(Qt::PointingHandCursor);
    gv->addWidget(_mergeHint);
    gv->addWidget(_mergeNoDupCB);
    gv->addWidget(_mergeButton, 0, Qt::AlignLeft);
    gv->addStretch();
    _tabs->addTab(merge, QString());

    // 4. split
    QWidget *split = new QWidget(_tabs);
    QVBoxLayout *sv = new QVBoxLayout(split);
    sv->setContentsMargins(0, 8, 0, 0);
    _splitHint = new QLabel(split);
    _splitHint->setObjectName("hint");
    _splitHint->setWordWrap(true);
    _splitFilesCB = new QCheckBox(split);
    _splitFilesCB->setChecked(true);
    _splitFilesSpin = new QSpinBox(split);
    _splitFilesSpin->setRange(1, 100000);
    _splitFilesSpin->setValue(50);
    _splitSizeCB = new QCheckBox(split);
    _splitSizeSpin = new QSpinBox(split);
    _splitSizeSpin->setRange(1, 100000);
    _splitSizeSpin->setValue(10);
    _splitUnitCB = new QComboBox(split);
    _splitUnitCB->addItems(QStringList() << "MB" << "GB");
    _splitUnitCB->setCurrentIndex(1);
    _splitInfo = new QLabel(split);
    _splitInfo->setObjectName("hint");
    _splitButton = new QPushButton(split);
    _splitButton->setObjectName("accentButton");
    _splitButton->setCursor(Qt::PointingHandCursor);
    QHBoxLayout *r1 = new QHBoxLayout();
    r1->addWidget(_splitFilesCB);
    r1->addWidget(_splitFilesSpin);
    r1->addStretch();
    QHBoxLayout *r2 = new QHBoxLayout();
    r2->addWidget(_splitSizeCB);
    r2->addWidget(_splitSizeSpin);
    r2->addWidget(_splitUnitCB);
    r2->addStretch();
    sv->addWidget(_splitHint);
    sv->addLayout(r1);
    sv->addLayout(r2);
    sv->addWidget(_splitInfo);
    sv->addWidget(_splitButton, 0, Qt::AlignLeft);
    sv->addStretch();
    _tabs->addTab(split, QString());

    // 5. duplicates
    QWidget *dup = new QWidget(_tabs);
    QVBoxLayout *dv = new QVBoxLayout(dup);
    dv->setContentsMargins(0, 8, 0, 0);
    _dupHint = new QLabel(dup);
    _dupHint->setObjectName("hint");
    _dupHint->setWordWrap(true);
    _dupSizeCB = new QCheckBox(dup);
    _dupFindButton = new QPushButton(dup);
    _dupFindButton->setCursor(Qt::PointingHandCursor);
    _dupInfo = new QLabel(dup);
    _dupInfo->setObjectName("hint");
    _dupTable = new QTableWidget(0, 3, dup);
    _dupTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    _dupTable->setSelectionMode(QAbstractItemView::NoSelection);
    _dupTable->verticalHeader()->hide();
    _dupTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    _dupSaveButton = new QPushButton(dup);
    _dupSaveButton->setObjectName("accentButton");
    _dupSaveButton->setCursor(Qt::PointingHandCursor);
    QHBoxLayout *dr = new QHBoxLayout();
    dr->addWidget(_dupSizeCB, 1);
    dr->addWidget(_dupFindButton);
    dv->addWidget(_dupHint);
    dv->addLayout(dr);
    dv->addWidget(_dupInfo);
    dv->addWidget(_dupTable, 1);
    dv->addWidget(_dupSaveButton, 0, Qt::AlignLeft);
    _tabs->addTab(dup, QString());

    // result of the last action
    _status = new QLabel(this);
    _status->setWordWrap(true);
    _status->setTextInteractionFlags(Qt::TextSelectableByMouse);
    _openFolderButton = new QPushButton(this);
    _openFolderButton->setCursor(Qt::PointingHandCursor);
    _openFolderButton->hide();
    QHBoxLayout *st = new QHBoxLayout();
    st->addWidget(_status, 1);
    st->addWidget(_openFolderButton);
    root->addLayout(st);

    connect(_chooseButton, &QAbstractButton::clicked, this, &NzbToolsWidget::_onChoose);
    connect(_removeButton, &QAbstractButton::clicked, this, &NzbToolsWidget::_onRemove);
    connect(_list, &QListWidget::currentRowChanged, this, &NzbToolsWidget::_onSelectionChanged);
    connect(_metaButton, &QAbstractButton::clicked, this, &NzbToolsWidget::_onSaveMeta);
    connect(_mergeButton, &QAbstractButton::clicked, this, &NzbToolsWidget::_onMerge);
    connect(_splitButton, &QAbstractButton::clicked, this, &NzbToolsWidget::_onSplit);
    connect(_dupFindButton, &QAbstractButton::clicked, this, &NzbToolsWidget::_onFindDuplicates);
    connect(_dupSaveButton, &QAbstractButton::clicked, this, &NzbToolsWidget::_onSaveWithoutDuplicates);
    connect(_dupSizeCB, &QAbstractButton::toggled, this, [this](){ _dupGroups.clear(); _dupTable->setRowCount(0); _dupInfo->clear(); _updateButtons(); });
    for (QCheckBox *cb : {_splitFilesCB, _splitSizeCB})
        connect(cb, &QAbstractButton::toggled, this, [this](){ _updateSplitInfo(); });
    connect(_splitFilesSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](){ _updateSplitInfo(); });
    connect(_splitSizeSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](){ _updateSplitInfo(); });
    connect(_splitUnitCB, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](){ _updateSplitInfo(); });
    connect(_dupTable, &QTableWidget::itemChanged, this, [this](){ _updateButtons(); });
    connect(_openFolderButton, &QAbstractButton::clicked, this, [this](){
        if (!_lastFolder.isEmpty())
            QDesktopServices::openUrl(QUrl::fromLocalFile(_lastFolder));
    });

    retranslate();
    _onSelectionChanged();
}

void NzbToolsWidget::retranslate()
{
    _title->setText(tr("NZB tools"));
    _subtitle->setText(tr("See what is inside an NZB, change its title or password, merge, split it or remove the files that are twice. "
                          "The NZB you open is never changed: the result is a new file next to it."));
    _listLbl->setText(tr("NZB files (choose them or drop them on this page)"));
    _chooseButton->setText(tr("Add NZB files..."));
    _removeButton->setText(tr("Remove from the list"));
    _tabs->setTabText(TAB_CONTENT, tr("Content"));
    _tabs->setTabText(TAB_META, tr("Title and password"));
    _tabs->setTabText(TAB_MERGE, tr("Merge"));
    _tabs->setTabText(TAB_SPLIT, tr("Split"));
    _tabs->setTabText(TAB_DUPLICATES, tr("Duplicate files"));
    _filesTable->setHorizontalHeaderLabels(QStringList() << tr("File") << tr("Size") << tr("Articles"));
    _metaHint->setText(tr("The title and the password are written in the head of the NZB. Leave one empty to remove it."));
    _titleLbl->setText(tr("Title"));
    _passLbl->setText(tr("Password"));
    _metaButton->setText(tr("Save as a new NZB"));
    _mergeHint->setText(tr("Puts all the NZB files of the list in one NZB (the title and the password are the ones of the first)."));
    _mergeNoDupCB->setText(tr("Remove the files that are twice"));
    _mergeButton->setText(tr("Merge the NZB files of the list"));
    _splitHint->setText(tr("Cuts the selected NZB in several NZB files. A part is closed as soon as one of the limits is reached; "
                           "a file is never cut."));
    _splitFilesCB->setText(tr("At most this number of files in a part:"));
    _splitSizeCB->setText(tr("At most this size in a part:"));
    _splitButton->setText(tr("Split the selected NZB"));
    _dupHint->setText(tr("Finds the files that are twice in the selected NZB. The first one of each group is kept; "
                         "check the ones you want to remove."));
    _dupSizeCB->setText(tr("Also the files with the same name and size but other Articles (posted again)"));
    _dupFindButton->setText(tr("Find"));
    _dupSaveButton->setText(tr("Save without the checked files"));
    _dupTable->setHorizontalHeaderLabels(QStringList() << tr("Remove") << tr("File") << tr("Size"));
    _openFolderButton->setText(tr("Open the folder"));
    _showContent();
    _updateSplitInfo();
}

QString NzbToolsWidget::_size(qint64 bytes)
{
    return QLocale().formattedDataSize(bytes, 1, QLocale::DataSizeTraditionalFormat);
}

int NzbToolsWidget::_current() const
{
    const int row = _list->currentRow();
    return row >= 0 && row < _loaded.size() ? row : -1;
}

const NzbToolsWidget::Loaded *NzbToolsWidget::_currentNzb() const
{
    const int row = _current();
    return row < 0 ? nullptr : &_loaded[row];
}

void NzbToolsWidget::dragEnterEvent(QDragEnterEvent *e)
{
    if (e->mimeData()->hasUrls())
        e->acceptProposedAction();
}

void NzbToolsWidget::dropEvent(QDropEvent *e)
{
    QStringList paths;
    for (const QUrl &url : e->mimeData()->urls())
        if (url.isLocalFile())
            paths << url.toLocalFile();
    addFiles(paths);
}

void NzbToolsWidget::_onChoose()
{
    const QStringList paths = QFileDialog::getOpenFileNames(this, tr("Choose NZB files"), _lastFolder, tr("NZB files (*.nzb);;All files (*)"));
    addFiles(paths);
}

void NzbToolsWidget::addFiles(const QStringList &paths)
{
    QStringList errors;
    int lastAdded = -1;
    for (const QString &path : paths)
    {
        bool already = false;
        for (const Loaded &l : _loaded)
            already = already || QFileInfo(l.path) == QFileInfo(path);
        if (already)
            continue;
        Loaded l;
        l.path = path;
        QString error;
        if (!NzbEditor::read(path, l.nzb, error))
        {
            errors << QString("%1: %2").arg(QFileInfo(path).fileName(), error);
            continue;
        }
        _loaded << l;
        _list->addItem(QFileInfo(path).fileName());
        _list->item(_list->count() - 1)->setToolTip(path);
        lastAdded = _loaded.size() - 1;
        _lastFolder = QFileInfo(path).absolutePath();
    }
    if (lastAdded >= 0)
        _list->setCurrentRow(lastAdded);
    if (!errors.isEmpty())
        _failed(errors.join("\n"));
    _updateButtons();
}

void NzbToolsWidget::_onRemove()
{
    const int row = _current();
    if (row < 0)
        return;
    _loaded.removeAt(row);
    delete _list->takeItem(row);
    _onSelectionChanged();
}

void NzbToolsWidget::_onSelectionChanged()
{
    _dupGroups.clear();
    _dupTable->setRowCount(0);
    _dupInfo->clear();
    const Loaded *l = _currentNzb();
    _titleEdit->setText(l ? l->nzb.title() : QString());
    _passEdit->setText(l ? l->nzb.password() : QString());
    _showContent();
    _updateSplitInfo();
    _updateButtons();
}

void NzbToolsWidget::_showContent()
{
    const Loaded *l = _currentNzb();
    _filesTable->setRowCount(0);
    if (!l)
    {
        _summary->setText(_loaded.isEmpty() ? tr("No NZB file yet.") : QString());
        return;
    }
    const NzbEditor::Nzb &n = l->nzb;
    QStringList lines;
    lines << tr("%n file(s), %1 Articles, %2", "", n.files.size()).arg(n.nbArticles()).arg(_size(n.bytes()));
    if (!n.title().isEmpty())
        lines << tr("Title: %1").arg(n.title());
    if (!n.password().isEmpty())
        lines << tr("Password: %1").arg(n.password());
    if (!n.groups().isEmpty())
        lines << tr("Groups: %1").arg(n.groups().join(", "));
    _summary->setText(lines.join("   |   "));
    _filesTable->setRowCount(n.files.size());
    for (int i = 0; i < n.files.size(); ++i)
    {
        _filesTable->setItem(i, 0, cell(n.files[i].name()));
        _filesTable->setItem(i, 1, cell(_size(n.files[i].bytes()), Qt::AlignRight | Qt::AlignVCenter));
        _filesTable->setItem(i, 2, cell(QString::number(n.files[i].segments.size()), Qt::AlignRight | Qt::AlignVCenter));
    }
}

qint64 NzbToolsWidget::_splitBytes() const
{
    if (!_splitSizeCB->isChecked())
        return 0;
    return static_cast<qint64>(_splitSizeSpin->value()) * (_splitUnitCB->currentIndex() == 0 ? sMB : sGB);
}

void NzbToolsWidget::_updateSplitInfo()
{
    _splitFilesSpin->setEnabled(_splitFilesCB->isChecked());
    _splitSizeSpin->setEnabled(_splitSizeCB->isChecked());
    _splitUnitCB->setEnabled(_splitSizeCB->isChecked());
    const Loaded *l = _currentNzb();
    if (!l || (!_splitFilesCB->isChecked() && !_splitSizeCB->isChecked()))
    {
        _splitInfo->clear();
        _updateButtons();
        return;
    }
    NzbEditor::SplitOptions opt;
    opt.maxFiles = _splitFilesCB->isChecked() ? _splitFilesSpin->value() : 0;
    opt.maxBytes = _splitBytes();
    _splitInfo->setText(tr("It gives %n NZB file(s).", "", NzbEditor::split(l->nzb, opt).size()));
    _updateButtons();
}

void NzbToolsWidget::_updateButtons()
{
    const bool one = _currentNzb() != nullptr;
    _removeButton->setEnabled(one);
    _metaButton->setEnabled(one);
    _mergeButton->setEnabled(_loaded.size() >= 2);
    _splitButton->setEnabled(one && (_splitFilesCB->isChecked() || _splitSizeCB->isChecked()));
    _dupFindButton->setEnabled(one);
    bool anyChecked = false;
    for (int r = 0; r < _dupTable->rowCount(); ++r)
        anyChecked = anyChecked || (_dupTable->item(r, 0) && _dupTable->item(r, 0)->checkState() == Qt::Checked);
    _dupSaveButton->setEnabled(one && anyChecked);
}

void NzbToolsWidget::_saved(const QStringList &paths)
{
    if (paths.isEmpty())
        return;
    _lastFolder = QFileInfo(paths.first()).absolutePath();
    QStringList names;
    for (const QString &p : paths)
        names << QFileInfo(p).fileName();
    _status->setStyleSheet(QString());
    _status->setText(tr("Saved: %1").arg(names.join(", ")));
    _openFolderButton->show();
}

void NzbToolsWidget::_failed(const QString &error)
{
    _status->setStyleSheet("color: #d13438;");
    _status->setText(error);
    _openFolderButton->hide();
}

void NzbToolsWidget::_onSaveMeta()
{
    const Loaded *l = _currentNzb();
    if (!l)
        return;
    NzbEditor::Nzb n = l->nzb;
    n.setMeta("title", _titleEdit->text().trimmed());
    n.setMeta("password", _passEdit->text());
    QString error;
    const QString out = NzbEditor::freePath(l->path, "_edited");
    if (NzbEditor::write(n, out, error))
        _saved(QStringList() << out);
    else
        _failed(error);
}

void NzbToolsWidget::_onMerge()
{
    if (_loaded.size() < 2)
        return;
    QList<NzbEditor::Nzb> all;
    for (const Loaded &l : _loaded)
        all << l.nzb;
    NzbEditor::Nzb merged = NzbEditor::merge(all);
    int removed = 0;
    if (_mergeNoDupCB->isChecked())
    {
        QSet<int> drop;
        for (const QList<int> &group : NzbEditor::duplicates(merged, NzbEditor::DuplicateMode::Identical))
            for (int i = 1; i < group.size(); ++i)
                drop.insert(group[i]);
        removed = drop.size();
        merged = NzbEditor::removeFiles(merged, drop);
    }
    QString error;
    const QString out = NzbEditor::freePath(_loaded.first().path, "_merged");
    if (NzbEditor::write(merged, out, error))
    {
        _saved(QStringList() << out);
        if (removed)
            _status->setText(_status->text() + "  " + tr("(%n identical file(s) removed)", "", removed));
    }
    else
        _failed(error);
}

void NzbToolsWidget::_onSplit()
{
    const Loaded *l = _currentNzb();
    if (!l)
        return;
    NzbEditor::SplitOptions opt;
    opt.maxFiles = _splitFilesCB->isChecked() ? _splitFilesSpin->value() : 0;
    opt.maxBytes = _splitBytes();
    const QList<NzbEditor::Nzb> parts = NzbEditor::split(l->nzb, opt);
    QStringList written;
    QString error;
    for (int i = 0; i < parts.size(); ++i)
    {
        const QString out = NzbEditor::freePath(l->path, QString("_part%1").arg(i + 1, QString::number(parts.size()).size(), 10, QChar('0')));
        if (!NzbEditor::write(parts[i], out, error))
        {
            _failed(error);
            return;
        }
        written << out;
    }
    _saved(written);
}

void NzbToolsWidget::_onFindDuplicates()
{
    const Loaded *l = _currentNzb();
    if (!l)
        return;
    const NzbEditor::DuplicateMode mode = _dupSizeCB->isChecked() ? NzbEditor::DuplicateMode::SameNameAndSize
                                                                  : NzbEditor::DuplicateMode::Identical;
    _dupGroups = NzbEditor::duplicates(l->nzb, mode);
    _dupTable->setRowCount(0);
    int extra = 0;
    for (const QList<int> &g : _dupGroups)
        extra += g.size() - 1;
    _dupInfo->setText(_dupGroups.isEmpty() ? tr("No file is twice.") : tr("%n file(s) found twice (the first one of each group is kept).", "", extra));
    for (const QList<int> &group : _dupGroups)
    {
        for (int k = 0; k < group.size(); ++k)
        {
            const NzbEditor::File &f = l->nzb.files[group[k]];
            const int row = _dupTable->rowCount();
            _dupTable->insertRow(row);
            QTableWidgetItem *check = cell(k == 0 ? tr("keep") : QString());
            if (k > 0)
            {
                check->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
                check->setCheckState(Qt::Checked);
            }
            check->setData(Qt::UserRole, group[k]);
            _dupTable->setItem(row, 0, check);
            _dupTable->setItem(row, 1, cell(f.name()));
            _dupTable->setItem(row, 2, cell(_size(f.bytes()), Qt::AlignRight | Qt::AlignVCenter));
        }
    }
    _dupTable->resizeColumnToContents(0);
    _updateButtons();
}

void NzbToolsWidget::_onSaveWithoutDuplicates()
{
    const Loaded *l = _currentNzb();
    if (!l)
        return;
    QSet<int> drop;
    for (int r = 0; r < _dupTable->rowCount(); ++r)
    {
        QTableWidgetItem *it = _dupTable->item(r, 0);
        if (it && it->checkState() == Qt::Checked)
            drop.insert(it->data(Qt::UserRole).toInt());
    }
    if (drop.isEmpty())
        return;
    QString error;
    const QString out = NzbEditor::freePath(l->path, "_nodup");
    if (NzbEditor::write(NzbEditor::removeFiles(l->nzb, drop), out, error))
        _saved(QStringList() << out);
    else
        _failed(error);
}
