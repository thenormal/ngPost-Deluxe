#include "SearchWidget.h"
#include "NgPost.h"
#include "hmi/NzbCheckDialog.h"
#include "utils/NfoWriter.h"

#include <QCheckBox>
#include <QProgressBar>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QStyle>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QCompleter>
#include <QLineEdit>
#include <QLocale>
#include <QMenu>
#include <QPushButton>
#include <QSpinBox>
#include <QStandardPaths>
#include <QStringListModel>
#include <QTimer>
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

const QString sTagSave  = "save";
const QString sTagCheck = "check";
const QString sTagSend  = "send:"; //!< + number of the job
const int     sAllIndexers = -1;   //!< data of the first item of the list of the indexers
const qint64  sGB = 1024LL * 1024 * 1024;
} // namespace

SearchWidget::SearchWidget(NgPost *ngPost, QWidget *parent) :
    QWidget(parent), _ngPost(ngPost), _client(new NewznabClient(this)), _saved(new SavedSearches(this)), _sender(new DownloaderClient(this))
{
    _saved->setUserAgent(QString("%1/%2").arg(QString::fromUtf8(NgPost::sAppName).remove(' '), NgPost::versionLabel().replace(' ', '-')));
    if (!_ngPost->_configPath.isEmpty())
        _saved->setFile(QFileInfo(_ngPost->_configPath).absoluteDir().absoluteFilePath("ngPost_searches.json"));
    if (!_ngPost->_configPath.isEmpty())
        _history.setFile(QFileInfo(_ngPost->_configPath).absoluteDir().absoluteFilePath("ngPost_search_history.json"));
    _client->setUserAgent(QString("%1/%2").arg(QString::fromUtf8(NgPost::sAppName).remove(' '), NgPost::versionLabel().replace(' ', '-')));
    _sender->setUserAgent(QString("%1/%2").arg(QString::fromUtf8(NgPost::sAppName).remove(' '), NgPost::versionLabel().replace(' ', '-')));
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
    _indexerCB->setMinimumWidth(160);
    _categoryCB = new QComboBox(_main);
    _categoryCB->setMinimumWidth(150);
    _queryEdit = new QLineEdit(_main);
    _queryEdit->setClearButtonEnabled(true);
    _historyModel = new QStringListModel(this);
    QCompleter *completer = new QCompleter(_historyModel, this);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    completer->setFilterMode(Qt::MatchContains);
    completer->setCompletionMode(QCompleter::PopupCompletion);
    completer->setMaxVisibleItems(10);
    _queryEdit->setCompleter(completer);
    // a suggestion chosen with the mouse or Enter starts the search (the text is already in the box)
    connect(completer, static_cast<void(QCompleter::*)(const QString &)>(&QCompleter::activated), this,
            [this](const QString &){ QTimer::singleShot(0, this, [this](){ _search(false); }); });
    _filtersButton = new QPushButton(_main);
    _filtersButton->setObjectName("filterChip");
    _filtersButton->setCheckable(true);
    _filtersButton->setCursor(Qt::PointingHandCursor);
    _searchButton = new QPushButton(_main);
    _searchButton->setObjectName("accentButton");
    _searchButton->setCursor(Qt::PointingHandCursor);
    bar->addWidget(_indexerCB);
    bar->addWidget(_categoryCB);
    bar->addWidget(_queryEdit, 1);
    bar->addWidget(_filtersButton);
    bar->addWidget(_searchButton);
    mv->addLayout(bar);

    // saved searches: checked again every few hours, a notice when something new appears
    QHBoxLayout *savedRow = new QHBoxLayout();
    savedRow->setSpacing(8);
    _savedButton = new QPushButton(_main);
    _savedMenu = new QMenu(_savedButton);
    _savedButton->setMenu(_savedMenu);
    _saveSearchButton = new QPushButton(_main);
    _everyLbl = new QLabel(_main);
    _everySB = new QSpinBox(_main);
    _everySB->setRange(1, 24);
    _everySB->setValue(_saved->hours());
    savedRow->addWidget(_savedButton);
    savedRow->addWidget(_saveSearchButton);
    savedRow->addStretch();
    savedRow->addWidget(_everyLbl);
    savedRow->addWidget(_everySB);
    mv->addLayout(savedRow);

    // filters: sent to the indexer with the search, and applied at once to the results shown
    _filtersBox = new QWidget(_main);
    QHBoxLayout *fl = new QHBoxLayout(_filtersBox);
    fl->setContentsMargins(0, 0, 0, 0);
    fl->setSpacing(6);
    _sizeLbl = new QLabel(_filtersBox);
    _minSizeSB = new QDoubleSpinBox(_filtersBox);
    _sizeToLbl = new QLabel(_filtersBox);
    _maxSizeSB = new QDoubleSpinBox(_filtersBox);
    for (QDoubleSpinBox *sb : {_minSizeSB, _maxSizeSB})
    {
        sb->setRange(0, 10000);
        sb->setDecimals(1);
        sb->setSingleStep(0.5);
        sb->setSuffix(" GB");
        sb->setMinimumWidth(90);
    }
    _ageLbl = new QLabel(_filtersBox);
    _maxAgeSB = new QSpinBox(_filtersBox);
    _maxAgeSB->setRange(0, 10000);
    _maxAgeSB->setMinimumWidth(80);
    _groupLbl = new QLabel(_filtersBox);
    _groupEdit = new QLineEdit(_filtersBox);
    _groupEdit->setClearButtonEnabled(true);
    _groupEdit->setMaximumWidth(200);
    _filesLbl = new QLabel(_filtersBox);
    _minFilesSB = new QSpinBox(_filtersBox);
    _minFilesSB->setRange(0, 100000);
    _minFilesSB->setMinimumWidth(70);
    _clearFiltersButton = new QPushButton(_filtersBox);
    for (QWidget *w : std::initializer_list<QWidget *>{_sizeLbl, _minSizeSB, _sizeToLbl, _maxSizeSB, _ageLbl, _maxAgeSB,
                                                      _groupLbl, _groupEdit, _filesLbl, _minFilesSB})
        fl->addWidget(w);
    fl->addStretch();
    fl->addWidget(_clearFiltersButton);
    _filtersBox->hide();
    mv->addWidget(_filtersBox);

    _status = new QLabel(_main);
    _status->setObjectName("hint");
    _status->setWordWrap(true);
    _status->setTextFormat(Qt::RichText);
    _status->setOpenExternalLinks(true);
    mv->addWidget(_status);
    // a thin bar that moves while the program waits for an indexer (search, download of an NZB): shows that it works
    _busyBar = new QProgressBar(_main);
    _busyBar->setObjectName("busyBar");
    _busyBar->setRange(0, 0);
    _busyBar->setTextVisible(false);
    _busyBar->hide();
    mv->addWidget(_busyBar);
    _limitsLbl = new QLabel(_main);
    _limitsLbl->setObjectName("hint");
    _limitsLbl->setWordWrap(true);
    _limitsLbl->hide();
    mv->addWidget(_limitsLbl);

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
    _table->sortByColumn(COL_AGE, Qt::AscendingOrder); // the most recent first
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
    _checkButton = new QPushButton(_main);
    _viewButton = new QPushButton(_main);
    _sendButton = new QPushButton(_main);
    _sendMenu = new QMenu(_sendButton);
    _saveButton = new QPushButton(_main);
    _saveButton->setObjectName("accentButton");
    _saveButton->setCursor(Qt::PointingHandCursor);
    low->addWidget(_folderLbl);
    low->addWidget(_folderButton);
    low->addWidget(_openCB);
    low->addWidget(_checkButton);
    low->addWidget(_viewButton);
    low->addWidget(_sendButton);
    low->addWidget(_saveButton);
    mv->addLayout(low);
    root->insertWidget(root->count() - 1, _main, 1);

    connect(_searchButton, &QAbstractButton::clicked, this, [this](){ _search(false); });
    connect(_queryEdit, &QLineEdit::returnPressed, this, [this](){ _search(false); });
    connect(_moreButton, &QAbstractButton::clicked, this, [this](){ _search(true); });
    connect(_saveButton, &QAbstractButton::clicked, this, [this](){ _saveSelected(false); });
    connect(_viewButton, &QAbstractButton::clicked, this, [this](){ _saveSelected(true); });
    connect(_checkButton, &QAbstractButton::clicked, this, &SearchWidget::_checkSelected);
    connect(_sendButton, &QAbstractButton::clicked, this, [this](){
        if (_programs.isEmpty())
            emit addDownloaderRequested();
        else if (_programs.size() == 1)
            _sendSelected(_programs.first());
        // several programs: the menu of the button opens
    });
    connect(_sender, &DownloaderClient::sent, this, [this](const QString &, const QString &, const QString &error, const QString &tag){
        _sendDone(tag, error);
    });
    connect(_table, &QTableWidget::itemDoubleClicked, this, [this](){ _saveSelected(); });
    connect(_table, &QTableWidget::itemSelectionChanged, this, &SearchWidget::_updateButtons);
    connect(_indexerCB, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](){ _fillCategories(); });
    connect(_filtersButton, &QAbstractButton::toggled, _filtersBox, &QWidget::setVisible);
    auto filtersChanged = [this](){ _updateFiltersButton(); _rebuildTable(); _updateStatus(); };
    connect(_minSizeSB, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, filtersChanged);
    connect(_maxSizeSB, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, filtersChanged);
    connect(_maxAgeSB, QOverload<int>::of(&QSpinBox::valueChanged), this, filtersChanged);
    connect(_minFilesSB, QOverload<int>::of(&QSpinBox::valueChanged), this, filtersChanged);
    connect(_groupEdit, &QLineEdit::textChanged, this, filtersChanged);
    connect(_clearFiltersButton, &QAbstractButton::clicked, this, [this](){
        _minSizeSB->setValue(0);
        _maxSizeSB->setValue(0);
        _maxAgeSB->setValue(0);
        _minFilesSB->setValue(0);
        _groupEdit->clear();
    });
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
    connect(_savedMenu, &QMenu::aboutToShow, this, &SearchWidget::_fillSavedMenu);
    connect(_saveSearchButton, &QAbstractButton::clicked, this, &SearchWidget::_saveSearch);
    connect(_everySB, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int hours){ _saved->setHours(hours); });
    connect(_saved, &SavedSearches::changed, this, &SearchWidget::_updateSaved);
    connect(_saved, &SavedSearches::found, this, &SearchWidget::savedFound);
    connect(_client, &NewznabClient::capsDone, this, [this](const QString &indexer, const QList<Newznab::Category> &cats, const QString &error){
        _caps.insert(indexer, error.isEmpty() && !cats.isEmpty() ? cats : Newznab::defaultCategories());
        const QList<Newznab::Indexer> sel = _selectedIndexers();
        if (sel.size() == 1 && sel.first().displayName() == indexer)
            _fillCategories();
    });
    connect(_client, &NewznabClient::nzbSaved, this, [this](const QString &path, const QString &error, const QString &tag){
        if (tag.startsWith(sTagSend))
        {   // NZB got to be sent to SABnzbd / NZBGet
            if (!error.isEmpty())
                _sendDone(tag, error);
            else
            {
                if (_sendJobs.contains(tag))
                    _checked.insert(_sendJobs.value(tag).nzbUrl, path); // got once: not asked again to the indexer
                _sendFile(tag, path);
            }
            return;
        }
        if (tag == sTagCheck)
        {   // check of the availability: the NZB is in a temporary folder, the window "Check an NZB" checks it
            _gettingCheck = false;
            _updateButtons();
            if (!error.isEmpty())
            {
                _setStatus(error.toHtmlEscaped(), 2);
                return;
            }
            _updateStatus();
            _checked.insert(_checkingUrl, path); // "Save the NZB" copies it: the indexer counts one download only
            NzbCheckDialog *dlg = new NzbCheckDialog(_ngPost, this);
            dlg->setAttribute(Qt::WA_DeleteOnClose);
            dlg->show();
            dlg->setNzb(path);
            return;
        }
        _saveDone(path, error);
    });

    retranslate();
    reloadIndexers();
    reloadDownloaders();
    _fillHistory();
    _saved->start();
}

SearchWidget::~SearchWidget()
{
    for (const QString &path : _checked)
        QFile::remove(path);
}

void SearchWidget::_saveDone(const QString &path, const QString &error)
{
    --_pendingSaves;
    if (error.isEmpty())
    {
        ++_savedOk;
        _lastSaved = path;
        _savedPaths << path;
        if (_ngPost->_openNzbAfterSave && !_viewAfterSave)
            QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    }
    else
        _lastSaveError = error;
    if (_pendingSaves <= 0)
        _saveFinished();
}

void SearchWidget::_saveFinished()
{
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
    if (_viewAfterSave && !_savedPaths.isEmpty())
        emit viewNzbRequested(_savedPaths);
    _viewAfterSave = false;
}

QString SearchWidget::_folder() const
{
    if (!_ngPost->_nzbDownloadPath.trimmed().isEmpty())
        return _ngPost->_nzbDownloadPath.trimmed();
    const QString dl = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    return dl.isEmpty() ? QDir::homePath() : dl;
}

Newznab::Filters SearchWidget::_filters() const
{
    Newznab::Filters f;
    f.minSize    = static_cast<qint64>(_minSizeSB->value() * sGB);
    f.maxSize    = static_cast<qint64>(_maxSizeSB->value() * sGB);
    f.maxAgeDays = _maxAgeSB->value();
    f.group      = _groupEdit->text().trimmed();
    f.minFiles   = _minFilesSB->value();
    return f;
}

QList<Newznab::Indexer> SearchWidget::_selectedIndexers() const
{
    const int i = _indexerCB->currentIndex();
    if (i < 0)
        return {};
    const int data = _indexerCB->itemData(i).toInt();
    if (data == sAllIndexers)
        return _active;
    if (data >= 0 && data < _active.size())
        return {_active.at(data)};
    return {};
}

const Newznab::Indexer *SearchWidget::_indexer(const QString &name) const
{
    for (const Newznab::Indexer &idx : _active)
        if (idx.displayName() == name)
            return &idx;
    return nullptr;
}

QList<int> SearchWidget::_selectedResults() const
{
    QList<int> out;
    if (!_table->selectionModel())
        return out;
    for (const QModelIndex &mi : _table->selectionModel()->selectedRows(COL_TITLE))
        if (QTableWidgetItem *it = _table->item(mi.row(), COL_TITLE))
        {
            const int i = it->data(Qt::UserRole).toInt();
            if (i >= 0 && i < _results.size())
                out << i;
        }
    return out;
}

void SearchWidget::retranslate()
{
    _title->setText(tr("Search"));
    _saveSearchButton->setText(tr("Save this search"));
    _saveSearchButton->setToolTip(tr("The search shown is checked again every few hours while the program is open: "
                                     "a notice tells you when new posts appear. Nothing is downloaded or sent by itself."));
    _everyLbl->setText(tr("Check the saved searches every"));
    _everySB->setSuffix(tr(" h"));
    _everySB->setToolTip(tr("Each check costs one request on each indexer of the search (the free accounts have few requests a day)."));
    _savedButton->setToolTip(tr("Open, check now, rename or remove a saved search"));
    _updateSaved();
    _subtitle->setText(tr("Find posts on Usenet with your indexers, then send their NZB file to SABnzbd or NZBGet, or save it. "
                          "ngPost does not download: your download program does."));
    _updateSendButton();
    _guideTitle->setText(tr("Add your first indexer"));
    _guideText->setText(tr("The search uses indexers with the Newznab API (the standard of Sonarr, Radarr and SABnzbd). "
                           "You need your own account on at least one indexer: its address and its API key are in your profile on the indexer."));
    _guideButton->setText(tr("Add an indexer"));
    _queryEdit->setPlaceholderText(tr("What are you looking for?"));
    _searchButton->setText(_pendingSearches > 0 ? tr("Searching...") : tr("Search"));
    _table->setHorizontalHeaderLabels({tr("Title"), tr("Size"), tr("Age"), tr("Category"), tr("Files"), tr("Newsgroup"), tr("Indexer")});
    _sizeLbl->setText(tr("Size from"));
    _sizeToLbl->setText(tr("to"));
    _ageLbl->setText(tr("Age up to"));
    _maxAgeSB->setSuffix(tr(" days"));
    _groupLbl->setText(tr("Newsgroup"));
    _groupEdit->setPlaceholderText(tr("a part of the name"));
    _filesLbl->setText(tr("Files at least"));
    for (QAbstractSpinBox *sb : std::initializer_list<QAbstractSpinBox *>{_minSizeSB, _maxSizeSB, _maxAgeSB, _minFilesSB})
        sb->setSpecialValueText(tr("any"));
    _clearFiltersButton->setText(tr("Clear the filters"));
    _filtersButton->setToolTip(tr("The filters are sent with the next search (the indexers that know them return less results) "
                                  "and they hide at once the results that do not match. "
                                  "A post is not hidden by an information that its indexer does not give."));
    _moreButton->setText(tr("More results"));
    _checkButton->setText(tr("Check availability..."));
    _checkButton->setToolTip(tr("Asks your servers (page Servers) if the Articles of the post are still there, before you save it. "
                                "The indexer counts it as a download."));
    _saveButton->setText(tr("Save the NZB"));
    _viewButton->setText(tr("View content"));
    _viewButton->setToolTip(tr("Saves the NZB file and opens it in the page NZB tools, to see its files, sizes and password before downloading."));
    _folderButton->setText(tr("Change..."));
    _openCB->setText(tr("Open after saving"));
    _openCB->setToolTip(tr("The NZB file is opened with the program of your computer for .nzb files (SABnzbd, NZBGet...)."));
    const QString folder = QDir::toNativeSeparators(_folder());
    _folderLbl->setText(tr("Saved in: %1").arg(fontMetrics().elidedText(folder, Qt::ElideMiddle, 220)));
    _folderLbl->setToolTip(folder);
    if (_indexerCB->count() > 1 && _indexerCB->itemData(0).toInt() == sAllIndexers)
        _indexerCB->setItemText(0, tr("All the indexers"));
    if (_categoryCB->count())
        _fillCategories();
    _updateFiltersButton();
    if (!_states.isEmpty())
        _updateStatus();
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
    const int previousData = _indexerCB->currentIndex() >= 0 ? _indexerCB->currentData().toInt() : sAllIndexers;
    const QString previousName = (previousData >= 0 && previousData < _active.size()) ? _active.at(previousData).displayName() : QString();
    _active.clear();
    for (const Newznab::Indexer &idx : _ngPost->_indexers)
        if (idx.enabled && idx.isValid())
            _active << idx;
    _caps.clear(); // the address or the key can have changed
    _indexerCB->blockSignals(true);
    _indexerCB->clear();
    if (_active.size() > 1)
        _indexerCB->addItem(tr("All the indexers"), sAllIndexers);
    int sel = 0;
    for (int i = 0; i < _active.size(); ++i)
    {
        _indexerCB->addItem(_active.at(i).displayName(), i);
        if (!previousName.isEmpty() && _active.at(i).displayName() == previousName)
            sel = _indexerCB->count() - 1;
    }
    _indexerCB->setCurrentIndex(_active.isEmpty() ? -1 : sel);
    _indexerCB->blockSignals(false);
    _guide->setVisible(_active.isEmpty());
    _main->setVisible(!_active.isEmpty());
    _saved->setIndexers(_active);
    _fillCategories();
}

void SearchWidget::_fillCategories()
{
    const QList<Newznab::Indexer> sel = _selectedIndexers();
    const int previous = _categoryCB->currentData().toInt();
    _categoryCB->blockSignals(true);
    _categoryCB->clear();
    _categoryCB->addItem(tr("All the categories"), 0);
    QList<Newznab::Category> cats = Newznab::defaultCategories(); // several indexers: the standard numbers, the same everywhere
    if (sel.size() == 1)
    {
        const QString name = sel.first().displayName();
        auto it = _caps.constFind(name);
        if (it != _caps.constEnd())
            cats = it.value();
        else
        {
            _caps.insert(name, cats); // asked once
            _client->caps(sel.first());
        }
    }
    for (const Newznab::Category &c : cats)
        _categoryCB->addItem(c.isSub ? QString("    %1").arg(c.name) : c.name, c.id);
    int i = _categoryCB->findData(previous);
    if (_wantedCategory)
    {   // category of a saved search opened
        const int w = _categoryCB->findData(_wantedCategory);
        if (w >= 0)
        {
            i = w;
            _wantedCategory = 0;
        }
    }
    _categoryCB->setCurrentIndex(i < 0 ? 0 : i);
    _categoryCB->blockSignals(false);
}

void SearchWidget::_search(bool more)
{
    if (!more)
    {
        const QList<Newznab::Indexer> sel = _selectedIndexers();
        if (sel.isEmpty())
            return;
        _query = _queryEdit->text().trimmed();
        _category = _categoryCB->currentData().toInt();
        if (_query.isEmpty() && _category == 0)
        {
            _setStatus(tr("Write what you are looking for, or choose a category."), 0);
            _queryEdit->setFocus();
            return;
        }
        if (_ngPost->_searchHistory && _history.add(_query))
            _fillHistory();
        _openedSaved = 0;
        _highlight.clear();
        _wantedCategory = 0;
        _startSearch(sel, _indexerCB->currentData().toInt() == sAllIndexers ? QString() : sel.first().displayName(),
                     _query, _category, _filters());
        return;
    }
    else
    {
        for (auto it = _states.begin(); it != _states.end(); ++it)
        {
            const Newznab::Indexer *idx = _indexer(it.key());
            if (idx && it->error.isEmpty() && it->total > it->received)
            {
                ++_pendingSearches;
                _client->search(*idx, _query, _category, it->received, _searchFilters);
            }
        }
    }
    _searchButton->setText(tr("Searching..."));
    _updateStatus();
    _updateButtons();
}

void SearchWidget::_startSearch(const QList<Newznab::Indexer> &indexers, const QString &indexerName, const QString &query,
                                int category, const Newznab::Filters &filters)
{
    _query = query;
    _category = category;
    _shownIndexer = indexerName;
    _client->abortSearches();
    _pendingSearches = 0;
    _searchFilters = filters;
    _results.clear();
    _states.clear();
    for (const Newznab::Indexer &idx : indexers)
    {
        _states.insert(idx.displayName(), IndexerState());
        ++_pendingSearches;
        _client->search(idx, _query, _category, 0, _searchFilters);
    }
    _table->setColumnHidden(COL_INDEXER, indexers.size() < 2);
    _rebuildTable();
    _searchButton->setText(tr("Searching..."));
    _updateStatus();
    _updateButtons();
}

void SearchWidget::_setFilters(const Newznab::Filters &filters)
{
    _minSizeSB->setValue(static_cast<double>(filters.minSize) / sGB);
    _maxSizeSB->setValue(static_cast<double>(filters.maxSize) / sGB);
    _maxAgeSB->setValue(filters.maxAgeDays);
    _minFilesSB->setValue(filters.minFiles);
    _groupEdit->setText(filters.group);
    if (!filters.isEmpty())
        _filtersButton->setChecked(true);
}

int SearchWidget::freshCount() const
{
    return _saved->totalFresh();
}

void SearchWidget::_saveSearch()
{
    if (_states.isEmpty())
    {
        _setStatus(tr("Search first: the search shown is the one saved."), 0);
        return;
    }
    QString name = _query.isEmpty() ? _categoryCB->currentText().trimmed() : _query;
    bool ok = false;
    name = QInputDialog::getText(this, tr("Save this search"),
                                 tr("Name of the search. It is checked again every %n hour(s) while the program is open, "
                                    "and you get a notice when new posts appear.", "", _saved->hours()),
                                 QLineEdit::Normal, name, &ok);
    if (!ok)
        return;
    SavedSearches::Search search;
    search.name = name.trimmed();
    search.indexer = _shownIndexer;
    search.query = _query;
    search.category = _category;
    search.filters = _searchFilters;
    _saved->add(search, _results);
    _setStatus(tr("Search saved: %1. The posts shown now are not new.").arg(name.trimmed().toHtmlEscaped()), 1);
}

void SearchWidget::openSaved(int id)
{
    const int i = _saved->indexOf(id);
    if (i < 0 || _active.isEmpty())
        return;
    const SavedSearches::Search s = _saved->searches().at(i);
    QList<Newznab::Indexer> indexers;
    int comboIndex = -1;
    for (int k = 0; k < _active.size(); ++k)
        if (s.indexer.isEmpty() || _active.at(k).displayName() == s.indexer)
        {
            indexers << _active.at(k);
            if (!s.indexer.isEmpty())
                comboIndex = _indexerCB->findData(k);
        }
    if (indexers.isEmpty())
    {
        _setStatus(tr("The indexer %1 of this saved search is not enabled.").arg(s.indexer.toHtmlEscaped()), 2);
        return;
    }
    if (s.indexer.isEmpty())
        comboIndex = _indexerCB->findData(sAllIndexers);
    if (comboIndex >= 0)
        _indexerCB->setCurrentIndex(comboIndex);   // (fills the categories)
    _wantedCategory = s.category;
    const int c = _categoryCB->findData(s.category);
    if (c >= 0)
    {
        _categoryCB->setCurrentIndex(c);
        _wantedCategory = 0;
    }
    _queryEdit->setText(s.query);
    _setFilters(s.filters);
    _highlight.clear();
    for (const QString &key : s.fresh)
        _highlight.insert(key);
    _openedSaved = id;
    _startSearch(indexers, s.indexer, s.query, s.category, s.filters);
}

void SearchWidget::_fillSavedMenu()
{
    _savedMenu->clear();
    const QList<SavedSearches::Search> &list = _saved->searches();
    if (list.isEmpty())
    {
        QAction *none = _savedMenu->addAction(tr("No saved search yet: search, then press \"Save this search\""));
        none->setEnabled(false);
        return;
    }
    const QLocale locale;
    for (const SavedSearches::Search &s : list)
    {
        const int id = s.id;
        const QString title = s.fresh.isEmpty() ? s.name : tr("%1  (%n new)", "", s.fresh.size()).arg(s.name);
        QMenu *sub = _savedMenu->addMenu(title);
        QStringList info;
        info << (s.indexer.isEmpty() ? tr("All the indexers") : s.indexer);
        if (!s.query.isEmpty())
            info << QString("\"%1\"").arg(s.query);
        if (s.filters.count())
            info << tr("%n filter(s)", "", s.filters.count());
        QAction *head = sub->addAction(info.join("  ·  "));
        head->setEnabled(false);
        if (s.lastCheck.isValid())
        {
            QAction *when = sub->addAction(tr("Last check: %1").arg(locale.toString(s.lastCheck.toLocalTime(), QLocale::ShortFormat)));
            when->setEnabled(false);
        }
        if (!s.lastError.isEmpty())
        {
            QAction *err = sub->addAction(tr("Error: %1").arg(s.lastError.left(120)));
            err->setEnabled(false);
        }
        sub->addSeparator();
        sub->addAction(tr("Open"), this, [this, id](){ openSaved(id); });
        sub->addAction(tr("Check now"), this, [this, id](){ _saved->checkNow(id); });
        sub->addAction(tr("Rename..."), this, [this, id](){
            const int i = _saved->indexOf(id);
            if (i < 0)
                return;
            bool ok = false;
            const QString name = QInputDialog::getText(this, tr("Rename the search"), tr("Name"), QLineEdit::Normal,
                                                       _saved->searches().at(i).name, &ok);
            if (ok)
                _saved->rename(id, name);
        });
        sub->addAction(tr("Remove"), this, [this, id](){ _saved->remove(id); });
    }
    _savedMenu->addSeparator();
    QAction *all = _savedMenu->addAction(tr("Check all now"), this, [this](){ _saved->checkNow(); });
    all->setToolTip(tr("Each check costs one request on each indexer."));
}

void SearchWidget::_updateSaved()
{
    const int fresh = _saved->totalFresh();
    const int n = _saved->searches().size();
    QString text = n ? tr("Saved searches (%1)").arg(n) : tr("Saved searches");
    if (fresh)
        text += "  " + tr("· %n new", "", fresh);
    if (_saved->isChecking())
        text += "  " + tr("· checking...");
    _savedButton->setText(text);
    _savedButton->setObjectName(fresh ? "accentButton" : "");
    _savedButton->style()->unpolish(_savedButton);
    _savedButton->style()->polish(_savedButton);
    emit freshChanged(fresh);
}

void SearchWidget::_onSearchDone(const Newznab::Page &page)
{
    auto it = _states.find(page.indexer);
    if (it == _states.end() || _pendingSearches <= 0)
        return; // an answer of an old search
    --_pendingSearches;
    if (!page.error.isEmpty())
        it->error = page.error;
    else
    {
        it->received += page.results.size();
        if (page.total >= 0)
            it->total = page.total;
        else // the indexer does not say how many: a full page means there can be more
            it->total = page.results.size() >= 100 ? it->received + 1 : it->received;
        Newznab::mergeResults(_results, page.results);
    }
    if (page.limits.isKnown())
    {
        it->limits = page.limits;
        _limits.insert(page.indexer, page.limits);
    }
    if (_pendingSearches == 0)
    {
        _searchButton->setText(tr("Search"));
        if (_openedSaved)
        {   // the saved search has been seen: its posts are not new anymore (they stay in bold until the next search)
            _saved->markSeen(_openedSaved, _results);
            _openedSaved = 0;
        }
    }
    _rebuildTable();
    _updateStatus();
    _updateButtons();
    if (_pendingSearches == 0 && !_highlight.isEmpty())
        _setStatus(_status->text() + "  ·  " + tr("%n new post(s) since the last time, in bold", "", _highlight.size()), 1);
}

void SearchWidget::_rebuildTable()
{
    const int sortCol = _table->horizontalHeader()->sortIndicatorSection();
    const Qt::SortOrder order = _table->horizontalHeader()->sortIndicatorOrder();
    const Newznab::Filters filters = _filters();
    const QDateTime now = QDateTime::currentDateTimeUtc();
    _table->setSortingEnabled(false);
    _table->clearContents();
    _table->setRowCount(0);
    for (int i = 0; i < _results.size(); ++i)
    {
        const Newznab::Result &r = _results.at(i);
        if (!filters.matches(r, now))
            continue;
        const int row = _table->rowCount();
        _table->insertRow(row);
        QTableWidgetItem *title = new QTableWidgetItem(r.title);
        title->setData(Qt::UserRole, i);
        QStringList tip;
        tip << r.title;
        if (!r.poster.isEmpty())
            tip << tr("Poster: %1").arg(r.poster);
        if (r.grabs >= 0)
            tip << tr("Downloads on the indexer: %1").arg(r.grabs);
        if (!_highlight.isEmpty() && _highlight.contains(Newznab::postKey(r)))
        {   // new post of the saved search opened
            QFont bold = title->font();
            bold.setBold(true);
            title->setFont(bold);
            tip.prepend(tr("New since the last time"));
        }
        title->setToolTip(tip.join("\n"));
        _table->setItem(row, COL_TITLE, title);
        _table->setItem(row, COL_SIZE, new SortItem(r.size > 0 ? NfoWriter::humanSize(r.size) : QString("-"), static_cast<double>(r.size)));
        const qint64 secs = r.date.isValid() ? r.date.secsTo(now) : -1;
        SortItem *age = new SortItem(_age(r.date), secs < 0 ? 1e12 : static_cast<double>(secs));
        if (r.date.isValid())
            age->setToolTip(QLocale().toString(r.date.toLocalTime(), QLocale::ShortFormat));
        _table->setItem(row, COL_AGE, age);
        _table->setItem(row, COL_CATEGORY, new QTableWidgetItem(r.category));
        _table->setItem(row, COL_FILES, new SortItem(r.files >= 0 ? QString::number(r.files) : QString("-"), r.files));
        _table->setItem(row, COL_GROUP, new QTableWidgetItem(r.group));
        QTableWidgetItem *indexer = new QTableWidgetItem((QStringList() << r.indexer << r.alsoOn).join(", "));
        if (!r.alsoOn.isEmpty())
            indexer->setToolTip(tr("Found on %n indexer(s): the NZB is taken from the first one", "", r.alsoOn.size() + 1));
        _table->setItem(row, COL_INDEXER, indexer);
        for (int c : {COL_SIZE, COL_AGE, COL_FILES})
            _table->item(row, c)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    }
    _table->setSortingEnabled(true);
    _table->sortByColumn(sortCol, order);
}

void SearchWidget::_updateStatus()
{
    // requests left for the day (only the indexers that say it)
    QStringList limits;
    for (auto it = _limits.constBegin(); it != _limits.constEnd(); ++it)
    {
        const Newznab::Limits &l = it.value();
        QStringList parts;
        if (l.apiMax > 0)
            parts << tr("%1 of %2 requests").arg(qMax(0, l.apiMax - qMax(0, l.apiCurrent))).arg(l.apiMax);
        if (l.grabMax > 0)
            parts << tr("%1 of %2 downloads").arg(qMax(0, l.grabMax - qMax(0, l.grabCurrent))).arg(l.grabMax);
        if (!parts.isEmpty())
            limits << QString("%1: %2").arg(it.key(), parts.join(", "));
    }
    _limitsLbl->setVisible(!limits.isEmpty());
    _limitsLbl->setText(tr("Left for today (at the last search): %1").arg(limits.join(" \xC2\xB7 ")));

    if (_states.isEmpty())
        return;
    const int shown = _table->rowCount(), hidden = _results.size() - shown;
    QStringList errors, perIndexer;
    for (auto it = _states.constBegin(); it != _states.constEnd(); ++it)
    {
        if (!it->error.isEmpty())
            errors << (_states.size() > 1 ? QString("%1: %2").arg(it.key(), it->error) : it->error);
        else if (_states.size() > 1)
            perIndexer << (it->total > it->received ? tr("%1: %2 of %3").arg(it.key()).arg(it->received).arg(it->total)
                                                    : QString("%1: %2").arg(it.key()).arg(it->received));
    }
    QString text;
    if (_pendingSearches > 0)
        text = _states.size() > 1 ? tr("Searching on %n indexer(s)...", "", _pendingSearches)
                                  : tr("Searching on %1...").arg(_states.constBegin().key());
    else if (_results.isEmpty() && !errors.isEmpty() && errors.size() == _states.size())
    {
        QStringList escaped;
        for (const QString &e : errors)
            escaped << e.toHtmlEscaped();
        _setStatus(escaped.join("<br/>"), 2);
        return;
    }
    else if (_results.isEmpty())
        text = tr("Nothing found. Try other words, or another category.");
    else
    {
        int total = 0;
        bool more = false;
        for (const IndexerState &s : _states)
        {
            total += qMax(s.total, s.received);
            more = more || (s.error.isEmpty() && s.total > s.received);
        }
        text = (more && _states.size() == 1) ? tr("%1 results shown out of %2").arg(_results.size()).arg(total)
                                              : tr("%n result(s)", "", _results.size());
        if (hidden > 0)
            text += " " + tr("(%n hidden by the filters)", "", hidden);
    }
    QString html = text.toHtmlEscaped();
    if (!perIndexer.isEmpty())
        html += " \xC2\xB7 " + perIndexer.join(", ").toHtmlEscaped();
    if (!errors.isEmpty())
    {
        const QString color = _ngPost->isDarkTheme() ? "#ff99a4" : "#c42b1c";
        for (const QString &e : errors)
            html += QString("<br/><span style=\"color:%1\">%2</span>").arg(color, e.toHtmlEscaped());
    }
    _setStatus(html, 0);
}

void SearchWidget::_saveSelected(bool view)
{
    if (_pendingSaves > 0)
        return;
    _viewAfterSave = view;
    _savedPaths.clear();
    const QList<int> indexes = _selectedResults();
    if (indexes.isEmpty())
        return;
    _savedOk = 0;
    _lastSaved.clear();
    _lastSaveError.clear();
    _pendingSaves = 0;
    QStringList copies;   // already got for a check of the availability
    for (int i : indexes)
    {
        const Newznab::Result &r = _results.at(i);
        const QString checked = _checked.value(r.nzbUrl);
        if (!checked.isEmpty() && QFile::exists(checked))
        {
            ++_pendingSaves;
            copies << checked + '\n' + r.title;
        }
        else if (const Newznab::Indexer *idx = _indexer(r.indexer))
        {
            ++_pendingSaves;
            _client->saveNzb(*idx, r, _folder(), sTagSave);
        }
    }
    if (_pendingSaves)
        _setStatus(tr("Saving %n NZB file(s)...", "", _pendingSaves), 0);
    _updateButtons();
    for (const QString &c : copies)
    {
        const QString from = c.section('\n', 0, 0), title = c.section('\n', 1);
        QDir().mkpath(_folder());
        const QString to = Newznab::uniquePath(_folder(), Newznab::safeFileName(title) + ".nzb");
        const bool copied = QFile::copy(from, to);
        _saveDone(copied ? to : QString(), copied ? QString() : tr("The file %1 cannot be written.").arg(QDir::toNativeSeparators(to)));
    }
}

void SearchWidget::_checkSelected()
{
    const QList<int> indexes = _selectedResults();
    if (indexes.size() != 1)
        return;
    const Newznab::Result &r = _results.at(indexes.first());
    const Newznab::Indexer *idx = _indexer(r.indexer);
    if (!idx)
        return;
    const QString checked = _checked.value(r.nzbUrl);
    if (!checked.isEmpty() && QFile::exists(checked))
    {   // already got: checked again without asking the indexer
        NzbCheckDialog *dlg = new NzbCheckDialog(_ngPost, this);
        dlg->setAttribute(Qt::WA_DeleteOnClose);
        dlg->show();
        dlg->setNzb(checked);
        return;
    }
    _checkingUrl = r.nzbUrl;
    _gettingCheck = true;
    _updateButtons();
    _setStatus(tr("Getting the NZB of %1 to check it...").arg(r.title.toHtmlEscaped()), 0);
    _client->saveNzb(*idx, r, _tmpDir(), sTagCheck);
}

QString SearchWidget::_tmpDir()
{
    if (_checkTmpDir.isEmpty())
        _checkTmpDir = QDir(QDir::tempPath()).filePath("ngPost-search-check");
    return _checkTmpDir;
}

void SearchWidget::_fillHistory()
{
    _historyModel->setStringList(_ngPost->_searchHistory ? _history.queries() : QStringList());
}

void SearchWidget::reloadHistory()
{
    _fillHistory();
}

void SearchWidget::clearHistory()
{
    _history.clear();
    _fillHistory();
}

void SearchWidget::reloadDownloaders()
{
    _programs.clear();
    for (const Downloader::Program &prog : _ngPost->_downloaders)
        if (prog.enabled && prog.isValid())
            _programs << prog;
    _updateSendButton();
    _updateButtons();
}

void SearchWidget::_updateSendButton()
{
    _sendMenu->clear();
    if (_programs.isEmpty())
    {
        _sendButton->setMenu(nullptr);
        _sendButton->setText(tr("Send to SABnzbd / NZBGet..."));
        _sendButton->setToolTip(tr("Add SABnzbd or NZBGet in the page Servers: the NZB files found are sent to them, and they download the posts."));
    }
    else if (_programs.size() == 1)
    {
        _sendButton->setMenu(nullptr);
        _sendButton->setText(tr("Send to %1").arg(_programs.first().displayName()));
        _sendButton->setToolTip(tr("The NZB of the selected posts is sent to %1 (%2), which downloads the posts.")
                                .arg(_programs.first().displayName(), Downloader::typeName(_programs.first().type)));
    }
    else
    {
        for (const Downloader::Program &prog : _programs)
            _sendMenu->addAction(prog.displayName(), this, [this, prog](){ _sendSelected(prog); });
        _sendButton->setMenu(_sendMenu);
        _sendButton->setText(tr("Send to"));
        _sendButton->setToolTip(tr("The NZB of the selected posts is sent to the program chosen, which downloads the posts."));
    }
}

void SearchWidget::_sendSelected(const Downloader::Program &program)
{
    if (!_sendJobs.isEmpty())
        return;
    const QList<int> indexes = _selectedResults();
    if (indexes.isEmpty())
        return;
    _sentOk = 0;
    _lastSendError.clear();
    _lastSentTo = program.displayName();
    QStringList ready; // tags of the NZB already got (check of the availability, or sent before)
    for (int i : indexes)
    {
        const Newznab::Result &r = _results.at(i);
        const Newznab::Indexer *idx = _indexer(r.indexer);
        const QString got = _checked.value(r.nzbUrl);
        const bool have = !got.isEmpty() && QFile::exists(got);
        if (!have && !idx)
            continue;
        const QString tag = sTagSend + QString::number(++_nextSendId);
        _sendJobs.insert(tag, SendJob{r.nzbUrl, r.title, program});
        if (have)
            ready << tag;
        else
            _client->saveNzb(*idx, r, _tmpDir(), tag);
    }
    if (_sendJobs.isEmpty())
        return;
    _setStatus(tr("Sending %n NZB file(s) to %1...", "", _sendJobs.size()).arg(_lastSentTo.toHtmlEscaped()), 0);
    _updateButtons();
    for (const QString &tag : ready)
        _sendFile(tag, _checked.value(_sendJobs.value(tag).nzbUrl));
}

void SearchWidget::_sendFile(const QString &tag, const QString &path)
{
    if (!_sendJobs.contains(tag))
        return;
    const SendJob &job = _sendJobs[tag];
    _sender->send(job.program, path, job.title, tag);
}

void SearchWidget::_sendDone(const QString &tag, const QString &error)
{
    if (!_sendJobs.contains(tag))
        return;
    const QString title = _sendJobs.take(tag).title;
    if (error.isEmpty())
        ++_sentOk;
    else
        _lastSendError = QString("%1: %2").arg(title, error);
    if (!_sendJobs.isEmpty())
    {
        _setStatus(tr("Sending %n NZB file(s) to %1...", "", _sendJobs.size()).arg(_lastSentTo.toHtmlEscaped()), 0);
        return;
    }
    if (!_lastSendError.isEmpty() && _sentOk == 0)
        _setStatus(_lastSendError.toHtmlEscaped(), 2);
    else if (!_lastSendError.isEmpty())
        _setStatus(tr("%n NZB file(s) sent to %1, the others failed: %2", "", _sentOk).arg(_lastSentTo.toHtmlEscaped(), _lastSendError.toHtmlEscaped()), 2);
    else if (_sentOk == 1)
        _setStatus(tr("Sent to %1: %2").arg(_lastSentTo.toHtmlEscaped(), title.toHtmlEscaped()), 1);
    else
        _setStatus(tr("%n NZB file(s) sent to %1", "", _sentOk).arg(_lastSentTo.toHtmlEscaped()), 1);
    _updateButtons();
}

void SearchWidget::_updateButtons()
{
    const int nbSelected = _selectedResults().size();
    _saveButton->setEnabled(nbSelected > 0 && _pendingSaves <= 0);
    _viewButton->setEnabled(nbSelected > 0 && _pendingSaves <= 0);
    _checkButton->setEnabled(nbSelected == 1 && !_gettingCheck);
    _sendButton->setEnabled(_programs.isEmpty() || (nbSelected > 0 && _sendJobs.isEmpty()));
    _searchButton->setEnabled(_pendingSearches <= 0);
    _busyBar->setVisible(_pendingSearches > 0 || _pendingSaves > 0 || _gettingCheck || !_sendJobs.isEmpty());
    bool more = false;
    for (const IndexerState &s : _states)
        more = more || (s.error.isEmpty() && s.total > s.received);
    _moreButton->setVisible(more && !_results.isEmpty());
    _moreButton->setEnabled(_pendingSearches <= 0);
}

void SearchWidget::_updateFiltersButton()
{
    const int n = _filters().count();
    _filtersButton->setText(n ? tr("Filters (%1)").arg(n) : tr("Filters"));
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
