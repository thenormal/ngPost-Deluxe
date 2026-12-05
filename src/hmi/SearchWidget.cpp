#include "SearchWidget.h"
#include "NgPost.h"
#include "utils/NfoWriter.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QStandardPaths>
#include <QTableWidget>
#include <QUrl>
#include <QVBoxLayout>

namespace
{
//! a cell sorted by a number (size, age, files) and not by its text
class SortItem : public QTableWidgetItem
{
public:
    SortItem(const QString &text, double value) : QTableWidgetItem(text), _value(value) {}
    bool operator<(const QTableWidgetItem &other) const override
    {
        const SortItem *o = dynamic_cast<const SortItem *>(&other);
        return o ? _value < o->_value : QTableWidgetItem::operator<(other);
    }
private:
    double _value;
};
} // namespace

SearchWidget::SearchWidget(NgPost *ngPost, QWidget *parent) :
    QWidget(parent), _ngPost(ngPost), _client(new NewznabClient(this))
{
    _client->setUserAgent(QString("%1/%2").arg(QString::fromUtf8(NgPost::sAppName).remove(' '), NgPost::versionLabel().replace(' ', '-')));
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

    // no indexer: what to do
    _guide = new QFrame(this);
    _guide->setObjectName("card");
    QVBoxLayout *gv = new QVBoxLayout(_guide);
    gv->setContentsMargins(18, 14, 18, 14);
    gv->setSpacing(8);
    _guideTitle = new QLabel(_guide);
    _guideTitle->setObjectName("cardTitle");
    _guideText = new QLabel(_guide);
    _guideText->setObjectName("hint");
    _guideText->setWordWrap(true);
    _guideButton = new QPushButton(_guide);
    _guideButton->setObjectName("accentButton");
    _guideButton->setCursor(Qt::PointingHandCursor);
    gv->addWidget(_guideTitle);
    gv->addWidget(_guideText);
    gv->addWidget(_guideButton, 0, Qt::AlignLeft);
    root->addWidget(_guide);
    root->addStretch(); // (taken by the results when the guide is hidden)
    connect(_guideButton, &QAbstractButton::clicked, this, &SearchWidget::addIndexerRequested);

    _main = new QWidget(this);
    QVBoxLayout *mv = new QVBoxLayout(_main);
    mv->setContentsMargins(0, 0, 0, 0);
    mv->setSpacing(8);
    QHBoxLayout *bar = new QHBoxLayout();
    bar->setSpacing(8);
    _indexerCB = new QComboBox(_main);
    _indexerCB->setMinimumWidth(150);
    _categoryCB = new QComboBox(_main);
    _categoryCB->setMinimumWidth(150);
    _queryEdit = new QLineEdit(_main);
    _queryEdit->setClearButtonEnabled(true);
    _searchButton = new QPushButton(_main);
    _searchButton->setObjectName("accentButton");
    _searchButton->setCursor(Qt::PointingHandCursor);
    bar->addWidget(_indexerCB);
    bar->addWidget(_categoryCB);
    bar->addWidget(_queryEdit, 1);
    bar->addWidget(_searchButton);
    mv->addLayout(bar);
    _status = new QLabel(_main);
    _status->setObjectName("hint");
    _status->setWordWrap(true);
    _status->setTextFormat(Qt::RichText);
    _status->setOpenExternalLinks(true);
    mv->addWidget(_status);

    _table = new QTableWidget(0, NB_COLUMNS, _main);
    _table->setSelectionBehavior(QAbstractItemView::SelectRows);
    _table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    _table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    _table->verticalHeader()->hide();
    _table->setAlternatingRowColors(true);
    _table->setShowGrid(false);
    _table->setWordWrap(false);
    _table->horizontalHeader()->setSectionResizeMode(COL_TITLE, QHeaderView::Stretch);
    for (int c = COL_SIZE; c < NB_COLUMNS; ++c)
        _table->horizontalHeader()->setSectionResizeMode(c, QHeaderView::ResizeToContents);
    _table->setSortingEnabled(true);
    mv->addWidget(_table, 1);

    QHBoxLayout *low = new QHBoxLayout();
    low->setSpacing(8);
    _moreButton = new QPushButton(_main);
    low->addWidget(_moreButton);
    low->addStretch();
    _folderLbl = new QLabel(_main);
    _folderLbl->setObjectName("hint");
    _folderButton = new QPushButton(_main);
    _openCB = new QCheckBox(_main);
    _saveButton = new QPushButton(_main);
    _saveButton->setObjectName("accentButton");
    _saveButton->setCursor(Qt::PointingHandCursor);
    low->addWidget(_folderLbl);
    low->addWidget(_folderButton);
    low->addWidget(_openCB);
    low->addWidget(_saveButton);
    mv->addLayout(low);
    root->insertWidget(root->count() - 1, _main, 1);

    connect(_searchButton, &QAbstractButton::clicked, this, [this](){ _search(false); });
    connect(_queryEdit, &QLineEdit::returnPressed, this, [this](){ _search(false); });
    connect(_moreButton, &QAbstractButton::clicked, this, [this](){ _search(true); });
    connect(_saveButton, &QAbstractButton::clicked, this, &SearchWidget::_saveSelected);
    connect(_table, &QTableWidget::itemDoubleClicked, this, [this](){ _saveSelected(); });
    connect(_table, &QTableWidget::itemSelectionChanged, this, &SearchWidget::_updateButtons);
    connect(_indexerCB, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](){ _fillCategories(); });
    connect(_folderButton, &QAbstractButton::clicked, this, [this](){
        const QString dir = QFileDialog::getExistingDirectory(this, tr("Folder of the NZB files"), _folder());
        if (dir.isEmpty())
            return;
        _ngPost->_nzbDownloadPath = dir;
        retranslate();
        emit settingsChanged();
    });
    _openCB->setChecked(_ngPost->_openNzbAfterSave);
    connect(_openCB, &QAbstractButton::toggled, this, [this](bool on){ _ngPost->_openNzbAfterSave = on; emit settingsChanged(); });
    connect(_client, &NewznabClient::searchDone, this, &SearchWidget::_onSearchDone);
    connect(_client, &NewznabClient::capsDone, this, [this](const QString &indexer, const QList<Newznab::Category> &cats, const QString &error){
        _caps.insert(indexer, error.isEmpty() && !cats.isEmpty() ? cats : Newznab::defaultCategories());
        if (const Newznab::Indexer *idx = _currentIndexer())
            if (idx->displayName() == indexer)
                _fillCategories();
    });
    connect(_client, &NewznabClient::nzbSaved, this, [this](const QString &path, const QString &error){
        --_pendingSaves;
        if (error.isEmpty())
        {
            ++_savedOk;
            _lastSaved = path;
            if (_ngPost->_openNzbAfterSave)
                QDesktopServices::openUrl(QUrl::fromLocalFile(path));
        }
        else
            _lastSaveError = error;
        if (_pendingSaves > 0)
            return;
        const QString folderLink = QString("<a href=\"%1\">%2</a>").arg(QUrl::fromLocalFile(_folder()).toString(), tr("open the folder"));
        if (!_lastSaveError.isEmpty() && _savedOk == 0)
            _setStatus(_lastSaveError.toHtmlEscaped(), 2);
        else if (!_lastSaveError.isEmpty())
            _setStatus(tr("%n NZB file(s) saved, the others failed: %1", "", _savedOk).arg(_lastSaveError.toHtmlEscaped()) + " - " + folderLink, 2);
        else if (_savedOk == 1)
            _setStatus(tr("Saved: %1").arg(QDir::toNativeSeparators(_lastSaved).toHtmlEscaped()) + " - " + folderLink, 1);
        else
            _setStatus(tr("%n NZB file(s) saved", "", _savedOk) + " - " + folderLink, 1);
        _updateButtons();
    });

    retranslate();
    reloadIndexers();
}

QString SearchWidget::_folder() const
{
    if (!_ngPost->_nzbDownloadPath.trimmed().isEmpty())
        return _ngPost->_nzbDownloadPath.trimmed();
    const QString dl = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    return dl.isEmpty() ? QDir::homePath() : dl;
}

const Newznab::Indexer *SearchWidget::_currentIndexer() const
{
    const int i = _indexerCB->currentIndex();
    return (i >= 0 && i < _active.size()) ? &_active.at(i) : nullptr;
}

void SearchWidget::retranslate()
{
    _title->setText(tr("Search"));
    _subtitle->setText(tr("Find posts on Usenet with your indexers and save their NZB file. ngPost does not download: "
                          "open the NZB with SABnzbd, NZBGet or your usual program."));
    _guideTitle->setText(tr("Add your first indexer"));
    _guideText->setText(tr("The search uses indexers with the Newznab API (the standard of Sonarr, Radarr and SABnzbd). "
                           "You need your own account on at least one indexer: its address and its API key are in your profile on the indexer."));
    _guideButton->setText(tr("Add an indexer"));
    _queryEdit->setPlaceholderText(tr("What are you looking for?"));
    _searchButton->setText(_searching ? tr("Searching...") : tr("Search"));
    _table->setHorizontalHeaderLabels({tr("Title"), tr("Size"), tr("Age"), tr("Category"), tr("Files"), tr("Newsgroup")});
    _moreButton->setText(tr("More results"));
    _saveButton->setText(tr("Save the NZB"));
    _folderButton->setText(tr("Change..."));
    _openCB->setText(tr("Open after saving"));
    _openCB->setToolTip(tr("The NZB file is opened with the program of your computer for .nzb files (SABnzbd, NZBGet...)."));
    const QString folder = QDir::toNativeSeparators(_folder());
    _folderLbl->setText(tr("Saved in: %1").arg(fontMetrics().elidedText(folder, Qt::ElideMiddle, 260)));
    _folderLbl->setToolTip(folder);
    if (_categoryCB->count())
        _fillCategories();
    _updateButtons();
}

void SearchWidget::refreshColors()
{
    if (!_status->text().isEmpty())
        _setStatus(_status->text(), _statusRole);
}

void SearchWidget::focusSearch()
{
    if (_main->isVisible())
    {
        _queryEdit->setFocus();
        _queryEdit->selectAll();
    }
}

void SearchWidget::reloadIndexers()
{
    const QString current = _currentIndexer() ? _currentIndexer()->displayName() : QString();
    _active.clear();
    for (const Newznab::Indexer &idx : _ngPost->_indexers)
        if (idx.enabled && idx.isValid())
            _active << idx;
    _caps.clear(); // the address or the key can have changed
    _indexerCB->blockSignals(true);
    _indexerCB->clear();
    int sel = 0;
    for (int i = 0; i < _active.size(); ++i)
    {
        _indexerCB->addItem(_active.at(i).displayName());
        if (_active.at(i).displayName() == current)
            sel = i;
    }
    _indexerCB->setCurrentIndex(_active.isEmpty() ? -1 : sel);
    _indexerCB->blockSignals(false);
    _guide->setVisible(_active.isEmpty());
    _main->setVisible(!_active.isEmpty());
    _fillCategories();
}

void SearchWidget::_fillCategories()
{
    const Newznab::Indexer *idx = _currentIndexer();
    const int previous = _categoryCB->currentData().toInt();
    _categoryCB->blockSignals(true);
    _categoryCB->clear();
    _categoryCB->addItem(tr("All the categories"), 0);
    QList<Newznab::Category> cats = Newznab::defaultCategories();
    if (idx)
    {
        auto it = _caps.constFind(idx->displayName());
        if (it != _caps.constEnd())
            cats = it.value();
        else
        {
            _caps.insert(idx->displayName(), cats); // asked once
            _client->caps(*idx);
        }
    }
    for (const Newznab::Category &c : cats)
        _categoryCB->addItem(c.isSub ? QString("    %1").arg(c.name) : c.name, c.id);
    const int i = _categoryCB->findData(previous);
    _categoryCB->setCurrentIndex(i < 0 ? 0 : i);
    _categoryCB->blockSignals(false);
}

void SearchWidget::_search(bool more)
{
    const Newznab::Indexer *idx = _currentIndexer();
    if (!idx)
        return;
    if (!more)
    {
        _query = _queryEdit->text().trimmed();
        _category = _categoryCB->currentData().toInt();
        if (_query.isEmpty() && _category == 0)
        {
            _setStatus(tr("Write what you are looking for, or choose a category."), 0);
            _queryEdit->setFocus();
            return;
        }
        _client->abortSearches();
        _results.clear();
        _total = -1;
        _table->setSortingEnabled(false);
        _table->setRowCount(0);
    }
    _searching = true;
    _setStatus(tr("Searching on %1...").arg(idx->displayName().toHtmlEscaped()), 0);
    _searchButton->setText(tr("Searching..."));
    _updateButtons();
    _client->search(*idx, _query, _category, more ? _results.size() : 0);
}

void SearchWidget::_onSearchDone(const Newznab::Page &page)
{
    if (!_searching)
        return; // an answer that came after a new search
    _searching = false;
    _searchButton->setText(tr("Search"));
    if (!page.error.isEmpty())
    {
        _setStatus(page.error.toHtmlEscaped(), 2);
        _updateButtons();
        return;
    }
    if (page.total >= 0)
        _total = page.total;
    const bool sorting = _table->isSortingEnabled();
    _table->setSortingEnabled(false);
    for (const Newznab::Result &r : page.results)
    {
        const int row = _table->rowCount();
        _table->insertRow(row);
        QTableWidgetItem *title = new QTableWidgetItem(r.title);
        title->setData(Qt::UserRole, _results.size()); // index in _results
        QStringList tip;
        tip << r.title;
        if (!r.poster.isEmpty())
            tip << tr("Poster: %1").arg(r.poster);
        if (r.grabs >= 0)
            tip << tr("Downloads on the indexer: %1").arg(r.grabs);
        title->setToolTip(tip.join("\n"));
        _table->setItem(row, COL_TITLE, title);
        _table->setItem(row, COL_SIZE, new SortItem(r.size > 0 ? NfoWriter::humanSize(r.size) : QString("-"), static_cast<double>(r.size)));
        const qint64 secs = r.date.isValid() ? r.date.secsTo(QDateTime::currentDateTimeUtc()) : -1;
        SortItem *age = new SortItem(_age(r.date), secs < 0 ? 1e12 : static_cast<double>(secs));
        if (r.date.isValid())
            age->setToolTip(QLocale().toString(r.date.toLocalTime(), QLocale::ShortFormat));
        _table->setItem(row, COL_AGE, age);
        _table->setItem(row, COL_CATEGORY, new QTableWidgetItem(r.category));
        _table->setItem(row, COL_FILES, new SortItem(r.files >= 0 ? QString::number(r.files) : QString("-"), r.files));
        _table->setItem(row, COL_GROUP, new QTableWidgetItem(r.group));
        for (int c = COL_SIZE; c <= COL_FILES; ++c)
            if (c != COL_CATEGORY)
                _table->item(row, c)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        _results << r;
    }
    _table->setSortingEnabled(true);
    if (!sorting)
        _table->sortByColumn(COL_AGE, Qt::AscendingOrder); // the most recent first
    if (_results.isEmpty())
        _setStatus(tr("Nothing found. Try other words, or another category."), 0);
    else if (_total > _results.size())
        _setStatus(tr("%1 results shown out of %2").arg(_results.size()).arg(_total), 0);
    else
        _setStatus(tr("%n result(s)", "", _results.size()), 0);
    _updateButtons();
}

void SearchWidget::_saveSelected()
{
    const Newznab::Indexer *idx = _currentIndexer();
    if (!idx || _pendingSaves > 0)
        return;
    QList<int> indexes;
    for (const QModelIndex &mi : _table->selectionModel()->selectedRows(COL_TITLE))
        indexes << _table->item(mi.row(), COL_TITLE)->data(Qt::UserRole).toInt();
    if (indexes.isEmpty())
        return;
    _savedOk = 0;
    _lastSaved.clear();
    _lastSaveError.clear();
    _pendingSaves = indexes.size();
    _setStatus(tr("Saving %n NZB file(s)...", "", indexes.size()), 0);
    _updateButtons();
    for (int i : indexes)
        if (i >= 0 && i < _results.size())
            _client->saveNzb(*idx, _results.at(i), _folder());
}

void SearchWidget::_updateButtons()
{
    const bool selected = _table->selectionModel() && _table->selectionModel()->hasSelection();
    _saveButton->setEnabled(selected && _pendingSaves <= 0);
    _searchButton->setEnabled(!_searching);
    _moreButton->setVisible(_total > _results.size() && !_results.isEmpty());
    _moreButton->setEnabled(!_searching);
}

void SearchWidget::_setStatus(const QString &text, int role)
{
    _statusRole = role;
    const bool dark = _ngPost->isDarkTheme();
    QString color;
    if (role == 1)
        color = dark ? "#6ccb5f" : "#107c10";
    else if (role == 2)
        color = dark ? "#ff99a4" : "#c42b1c";
    _status->setStyleSheet(color.isEmpty() ? QString() : QString("color: %1;").arg(color));
    _status->setText(text);
}

QString SearchWidget::_age(const QDateTime &date)
{
    if (!date.isValid())
        return "-";
    const qint64 secs = qMax<qint64>(0, date.secsTo(QDateTime::currentDateTimeUtc()));
    if (secs < 3600)
        return tr("%1 min").arg(qMax<qint64>(1, secs / 60));
    if (secs < 48 * 3600)
        return tr("%1 h").arg(secs / 3600);
    return tr("%1 days").arg(secs / 86400);
}
