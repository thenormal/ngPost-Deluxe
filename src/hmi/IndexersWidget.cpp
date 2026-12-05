#include "IndexersWidget.h"
#include "NgPost.h"

#include <QAction>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

IndexersWidget::IndexersWidget(NgPost *ngPost, QWidget *parent) :
    QWidget(parent), _ngPost(ngPost), _client(new NewznabClient(this))
{
    _client->setTimeout(20000);
    _client->setUserAgent(QString("%1/%2").arg(QString::fromUtf8(NgPost::sAppName).remove(' '), NgPost::versionLabel().replace(' ', '-')));

    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum); // the servers above keep the space
    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    QFrame *card = new QFrame(this);
    card->setObjectName("card");
    outer->addWidget(card);
    QVBoxLayout *v = new QVBoxLayout(card);
    v->setContentsMargins(16, 12, 16, 12);
    v->setSpacing(8);
    _title = new QLabel(card);
    _title->setObjectName("cardTitle");
    _hint = new QLabel(card);
    _hint->setObjectName("hint");
    _hint->setWordWrap(true);
    v->addWidget(_title);
    v->addWidget(_hint);

    QHBoxLayout *h = new QHBoxLayout();
    h->setSpacing(14);
    QVBoxLayout *left = new QVBoxLayout();
    _list = new QListWidget(card);
    _list->setFixedWidth(230);
    _list->setFixedHeight(120);
    left->addWidget(_list, 1);
    QHBoxLayout *buttons = new QHBoxLayout();
    _addButton = new QPushButton(card);
    _delButton = new QPushButton(card);
    buttons->addWidget(_addButton);
    buttons->addWidget(_delButton);
    left->addLayout(buttons);
    h->addLayout(left);

    QVBoxLayout *right = new QVBoxLayout();
    _emptyLbl = new QLabel(card);
    _emptyLbl->setObjectName("hint");
    _emptyLbl->setWordWrap(true);
    right->addWidget(_emptyLbl);
    _formBox = new QWidget(card);
    QFormLayout *form = new QFormLayout(_formBox);
    form->setContentsMargins(0, 0, 0, 0);
    _nameEdit = new QLineEdit(_formBox);
    _urlEdit  = new QLineEdit(_formBox);
    _urlEdit->setPlaceholderText("https://indexer.example/api");
    _keyEdit  = new QLineEdit(_formBox);
    _keyEdit->setEchoMode(QLineEdit::Password);
    _showKeyAction = _keyEdit->addAction(QIcon(":/icons/eye.png"), QLineEdit::TrailingPosition);
    _nameLbl = new QLabel(_formBox);
    _urlLbl  = new QLabel(_formBox);
    _keyLbl  = new QLabel(_formBox);
    form->addRow(_nameLbl, _nameEdit);
    form->addRow(_urlLbl, _urlEdit);
    form->addRow(_keyLbl, _keyEdit);
    _warning = new QLabel(_formBox);
    _warning->setWordWrap(true);
    form->addRow(QString(), _warning);
    QHBoxLayout *test = new QHBoxLayout();
    _testButton = new QPushButton(_formBox);
    _testLbl = new QLabel(_formBox);
    _testLbl->setWordWrap(true);
    test->addWidget(_testButton);
    test->addWidget(_testLbl, 1);
    form->addRow(QString(), test);
    right->addWidget(_formBox);
    right->addStretch();
    h->addLayout(right, 1);
    v->addLayout(h);

    connect(_addButton, &QAbstractButton::clicked, this, &IndexersWidget::addNew);
    connect(_delButton, &QAbstractButton::clicked, this, [this](){
        const int row = _list->currentRow();
        if (row < 0 || row >= _indexers.size())
            return;
        _indexers.removeAt(row);
        _fillList();
        _list->setCurrentRow(qMin(row, _indexers.size() - 1));
        emit changed();
    });
    connect(_list, &QListWidget::currentRowChanged, this, &IndexersWidget::_loadForm);
    connect(_list, &QListWidget::itemChanged, this, [this](QListWidgetItem *item){
        const int row = _list->row(item);
        if (_loading || row < 0 || row >= _indexers.size())
            return;
        const bool on = item->checkState() == Qt::Checked;
        if (_indexers[row].enabled != on)
        {
            _indexers[row].enabled = on;
            emit changed();
        }
    });
    for (QLineEdit *e : {_nameEdit, _urlEdit, _keyEdit})
        connect(e, &QLineEdit::textEdited, this, &IndexersWidget::_formEdited);
    connect(_showKeyAction, &QAction::triggered, this, [this](){
        _keyEdit->setEchoMode(_keyEdit->echoMode() == QLineEdit::Password ? QLineEdit::Normal : QLineEdit::Password);
    });
    connect(_testButton, &QAbstractButton::clicked, this, [this](){
        const int row = _list->currentRow();
        if (row < 0 || row >= _indexers.size())
            return;
        if (!_indexers.at(row).isValid())
        {
            _testLbl->setText(tr("Write the address and the API key first."));
            return;
        }
        _testedRow = row;
        _testButton->setEnabled(false);
        _testLbl->setStyleSheet(QString());
        _testLbl->setText(tr("Testing..."));
        _client->caps(_indexers.at(row));
    });
    connect(_client, &NewznabClient::capsDone, this, [this](const QString &, const QList<Newznab::Category> &cats, const QString &error){
        _testButton->setEnabled(true);
        const bool dark = _ngPost->isDarkTheme();
        if (error.isEmpty())
        {
            _testLbl->setStyleSheet(QString("color: %1;").arg(dark ? "#6ccb5f" : "#107c10"));
            _testLbl->setText(tr("It works: the indexer answered (%n categories).", "", cats.size()));
        }
        else
        {
            _testLbl->setStyleSheet(QString("color: %1;").arg(dark ? "#ff99a4" : "#c42b1c"));
            _testLbl->setText(error);
        }
    });
    retranslate();
    _fillList();
}

void IndexersWidget::retranslate()
{
    _title->setText(tr("Indexers (page Search)"));
    _hint->setText(tr("To search on Usenet you need an account on an indexer that has the Newznab API (the one used by Sonarr, Radarr and SABnzbd). "
                      "The address and the API key are in the profile or the API page of your account."));
    _addButton->setText(tr("Add"));
    _delButton->setText(tr("Remove"));
    _nameLbl->setText(tr("Name"));
    _urlLbl->setText(tr("Address"));
    _keyLbl->setText(tr("API key"));
    _showKeyAction->setToolTip(tr("Show / hide the API key"));
    _testButton->setText(tr("Test connection"));
    _emptyLbl->setText(tr("No indexer yet: press Add."));
    _nameEdit->setPlaceholderText(tr("for example: My indexer"));
    _updateWarning();
}

void IndexersWidget::setIndexers(const QList<Newznab::Indexer> &indexers)
{
    _indexers = indexers;
    _fillList();
    if (!_indexers.isEmpty())
        _list->setCurrentRow(0);
}

void IndexersWidget::addNew()
{
    Newznab::Indexer idx;
    idx.name = tr("Indexer %1").arg(_indexers.size() + 1);
    _indexers << idx;
    _fillList();
    _list->setCurrentRow(_indexers.size() - 1);
    _urlEdit->setFocus();
    emit changed();
}

void IndexersWidget::_fillList()
{
    _loading = true;
    const int row = _list->currentRow();
    _list->clear();
    for (const Newznab::Indexer &idx : _indexers)
    {
        QListWidgetItem *item = new QListWidgetItem(idx.displayName().isEmpty() ? tr("(no address)") : idx.displayName(), _list);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(idx.enabled ? Qt::Checked : Qt::Unchecked);
    }
    if (row >= 0 && row < _list->count())
        _list->setCurrentRow(row);
    _loading = false;
    const bool any = !_indexers.isEmpty();
    _formBox->setVisible(any);
    _emptyLbl->setVisible(!any);
    _delButton->setEnabled(any);
    if (!any)
        _loadForm(-1);
}

void IndexersWidget::_loadForm(int row)
{
    _loading = true;
    const bool ok = row >= 0 && row < _indexers.size();
    const Newznab::Indexer idx = ok ? _indexers.at(row) : Newznab::Indexer();
    _nameEdit->setText(idx.name);
    _urlEdit->setText(idx.url);
    _keyEdit->setText(idx.apiKey);
    _keyEdit->setEchoMode(QLineEdit::Password);
    if (row != _testedRow)
    {
        _testLbl->clear();
        _testLbl->setStyleSheet(QString());
    }
    _loading = false;
    _updateWarning();
}

void IndexersWidget::_formEdited()
{
    const int row = _list->currentRow();
    if (_loading || row < 0 || row >= _indexers.size())
        return;
    Newznab::Indexer &idx = _indexers[row];
    idx.name   = _nameEdit->text().trimmed();
    idx.url    = _urlEdit->text().trimmed();
    idx.apiKey = _keyEdit->text().trimmed();
    if (QListWidgetItem *item = _list->item(row))
    {
        _loading = true;
        item->setText(idx.displayName().isEmpty() ? tr("(no address)") : idx.displayName());
        _loading = false;
    }
    _testedRow = -1;
    _testLbl->clear();
    _updateWarning();
    emit changed();
}

void IndexersWidget::_updateWarning()
{
    const int row = _list ? _list->currentRow() : -1;
    const bool http = row >= 0 && row < _indexers.size() && _indexers.at(row).isPlainHttp();
    _warning->setVisible(http);
    if (http)
    {
        _warning->setStyleSheet(QString("color: %1;").arg(_ngPost->isDarkTheme() ? "#fce100" : "#9d5d00"));
        _warning->setText(tr("The address starts with http://: the API key travels in clear text. Use https:// if the indexer supports it."));
    }
}
