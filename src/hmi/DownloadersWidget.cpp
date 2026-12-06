#include "DownloadersWidget.h"
#include "NgPost.h"

#include <QAction>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

DownloadersWidget::DownloadersWidget(NgPost *ngPost, QWidget *parent) :
    QWidget(parent), _ngPost(ngPost), _client(new DownloaderClient(this))
{
    _client->setTimeout(15000);
    _client->setUserAgent(QString("%1/%2").arg(QString::fromUtf8(NgPost::sAppName).remove(' '), NgPost::versionLabel().replace(' ', '-')));

    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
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
    left->addStretch();
    h->addLayout(left);

    QVBoxLayout *right = new QVBoxLayout();
    _emptyLbl = new QLabel(card);
    _emptyLbl->setObjectName("hint");
    _emptyLbl->setWordWrap(true);
    right->addWidget(_emptyLbl);
    _formBox = new QWidget(card);
    QFormLayout *form = _form = new QFormLayout(_formBox);
    form->setContentsMargins(0, 0, 0, 0);
    _typeCB = new QComboBox(_formBox);
    _typeCB->addItem(Downloader::typeName(Downloader::SABNZBD), Downloader::SABNZBD);
    _typeCB->addItem(Downloader::typeName(Downloader::NZBGET), Downloader::NZBGET);
    _nameEdit = new QLineEdit(_formBox);
    _urlEdit  = new QLineEdit(_formBox);
    _keyEdit  = new QLineEdit(_formBox);
    _keyEdit->setEchoMode(QLineEdit::Password);
    _showKeyAction = _keyEdit->addAction(QIcon(":/icons/eye.png"), QLineEdit::TrailingPosition);
    _userEdit = new QLineEdit(_formBox);
    _passEdit = new QLineEdit(_formBox);
    _passEdit->setEchoMode(QLineEdit::Password);
    _showPassAction = _passEdit->addAction(QIcon(":/icons/eye.png"), QLineEdit::TrailingPosition);
    _catEdit  = new QLineEdit(_formBox);
    _typeLbl = new QLabel(_formBox);
    _nameLbl = new QLabel(_formBox);
    _urlLbl  = new QLabel(_formBox);
    _keyLbl  = new QLabel(_formBox);
    _userLbl = new QLabel(_formBox);
    _passLbl = new QLabel(_formBox);
    _catLbl  = new QLabel(_formBox);
    form->addRow(_typeLbl, _typeCB);
    form->addRow(_nameLbl, _nameEdit);
    form->addRow(_urlLbl, _urlEdit);
    form->addRow(_keyLbl, _keyEdit);
    // username and password (NZBGet) take the place of the API key when needed (cf _updateFields)
    _userLbl->hide();
    _userEdit->hide();
    _passLbl->hide();
    _passEdit->hide();
    form->addRow(_catLbl, _catEdit);
    _where = new QLabel(_formBox);
    _where->setObjectName("hint");
    _where->setWordWrap(true);
    form->addRow(QString(), _where);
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

    connect(_addButton, &QAbstractButton::clicked, this, &DownloadersWidget::addNew);
    connect(_delButton, &QAbstractButton::clicked, this, [this](){
        const int row = _list->currentRow();
        if (row < 0 || row >= _programs.size())
            return;
        _programs.removeAt(row);
        _testedRow = -1;
        _fillList();
        _list->setCurrentRow(qMin(row, _programs.size() - 1));
        emit changed();
    });
    connect(_list, &QListWidget::currentRowChanged, this, &DownloadersWidget::_loadForm);
    connect(_list, &QListWidget::itemChanged, this, [this](QListWidgetItem *item){
        const int row = _list->row(item);
        if (_loading || row < 0 || row >= _programs.size())
            return;
        const bool on = item->checkState() == Qt::Checked;
        if (_programs[row].enabled != on)
        {
            _programs[row].enabled = on;
            emit changed();
        }
    });
    connect(_typeCB, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &DownloadersWidget::_typeChanged);
    for (QLineEdit *e : {_nameEdit, _urlEdit, _keyEdit, _userEdit, _passEdit, _catEdit})
        connect(e, &QLineEdit::textEdited, this, &DownloadersWidget::_formEdited);
    connect(_showKeyAction, &QAction::triggered, this, [this](){
        _keyEdit->setEchoMode(_keyEdit->echoMode() == QLineEdit::Password ? QLineEdit::Normal : QLineEdit::Password);
    });
    connect(_showPassAction, &QAction::triggered, this, [this](){
        _passEdit->setEchoMode(_passEdit->echoMode() == QLineEdit::Password ? QLineEdit::Normal : QLineEdit::Password);
    });
    connect(_testButton, &QAbstractButton::clicked, this, [this](){
        const int row = _list->currentRow();
        if (row < 0 || row >= _programs.size())
            return;
        if (!_programs.at(row).isValid())
        {
            _setTestText(_programs.at(row).type == Downloader::NZBGET ? tr("Write the address first.")
                                                                      : tr("Write the address and the API key first."), 2);
            return;
        }
        _testedRow = row;
        _testButton->setEnabled(false);
        _setTestText(tr("Testing..."), 0);
        _client->test(_programs.at(row));
    });
    connect(_client, &DownloaderClient::tested, this, [this](const QString &, const QString &info, const QString &error){
        _testButton->setEnabled(true);
        if (error.isEmpty())
            _setTestText(tr("It works (%1).").arg(info), 1);
        else
            _setTestText(error, 2);
    });
    retranslate();
    _fillList();
}

void DownloadersWidget::retranslate()
{
    _title->setText(tr("Download programs (page Search)"));
    _hint->setText(tr("SABnzbd or NZBGet on this computer, on a NAS or on a server: the page Search sends them the NZB files it finds, "
                      "and they download the posts. ngPost sends the file itself, so the API key of your indexer is not given to them."));
    _addButton->setText(tr("Add"));
    _delButton->setText(tr("Remove"));
    _typeLbl->setText(tr("Program"));
    _nameLbl->setText(tr("Name"));
    _urlLbl->setText(tr("Address"));
    _keyLbl->setText(tr("API key"));
    _userLbl->setText(tr("Username"));
    _passLbl->setText(tr("Password"));
    _catLbl->setText(tr("Category"));
    _showKeyAction->setToolTip(tr("Show / hide the API key"));
    _showPassAction->setToolTip(tr("Show / hide the password"));
    _testButton->setText(tr("Test connection"));
    _emptyLbl->setText(tr("No download program yet: press Add."));
    _nameEdit->setPlaceholderText(tr("for example: SABnzbd on the NAS"));
    _catEdit->setPlaceholderText(tr("empty: the default category of the program"));
    _updateFields();
}

void DownloadersWidget::setPrograms(const QList<Downloader::Program> &programs)
{
    _programs = programs;
    _fillList();
    if (!_programs.isEmpty())
        _list->setCurrentRow(0);
}

void DownloadersWidget::addNew()
{
    Downloader::Program prog;
    prog.url = Downloader::defaultUrl(prog.type);
    _programs << prog;
    _fillList();
    _list->setCurrentRow(_programs.size() - 1);
    _keyEdit->setFocus();
    emit changed();
}

void DownloadersWidget::_fillList()
{
    _loading = true;
    const int row = _list->currentRow();
    _list->clear();
    for (const Downloader::Program &prog : _programs)
    {
        QListWidgetItem *item = new QListWidgetItem(prog.displayName(), _list);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(prog.enabled ? Qt::Checked : Qt::Unchecked);
    }
    if (row >= 0 && row < _list->count())
        _list->setCurrentRow(row);
    _loading = false;
    const bool any = !_programs.isEmpty();
    _formBox->setVisible(any);
    _emptyLbl->setVisible(!any);
    _delButton->setEnabled(any);
    if (!any)
        _loadForm(-1);
}

void DownloadersWidget::_loadForm(int row)
{
    _loading = true;
    const bool ok = row >= 0 && row < _programs.size();
    const Downloader::Program prog = ok ? _programs.at(row) : Downloader::Program();
    _typeCB->setCurrentIndex(_typeCB->findData(prog.type));
    _nameEdit->setText(prog.name);
    _urlEdit->setText(prog.url);
    _keyEdit->setText(prog.apiKey);
    _keyEdit->setEchoMode(QLineEdit::Password);
    _userEdit->setText(prog.user);
    _passEdit->setText(prog.password);
    _passEdit->setEchoMode(QLineEdit::Password);
    _catEdit->setText(prog.category);
    if (row != _testedRow)
        _setTestText(QString(), 0);
    _loading = false;
    _updateFields();
}

void DownloadersWidget::_formEdited()
{
    const int row = _list->currentRow();
    if (_loading || row < 0 || row >= _programs.size())
        return;
    Downloader::Program &prog = _programs[row];
    prog.name     = _nameEdit->text().trimmed();
    prog.url      = _urlEdit->text().trimmed();
    prog.apiKey   = _keyEdit->text().trimmed();
    prog.user     = _userEdit->text().trimmed();
    prog.password = _passEdit->text();
    prog.category = _catEdit->text().trimmed();
    if (QListWidgetItem *item = _list->item(row))
    {
        _loading = true;
        item->setText(prog.displayName());
        _loading = false;
    }
    _testedRow = -1;
    _setTestText(QString(), 0);
    _updateFields();
    emit changed();
}

void DownloadersWidget::_typeChanged()
{
    const int row = _list->currentRow();
    if (_loading || row < 0 || row >= _programs.size())
        return;
    Downloader::Program &prog = _programs[row];
    const Downloader::Type type = static_cast<Downloader::Type>(_typeCB->currentData().toInt());
    if (prog.type == type)
        return;
    // the usual address of the other program, if the address was the usual one of the first
    if (prog.url.isEmpty() || prog.url == Downloader::defaultUrl(prog.type))
    {
        prog.url = Downloader::defaultUrl(type);
        _loading = true;
        _urlEdit->setText(prog.url);
        _loading = false;
    }
    prog.type = type;
    _formEdited();
}

void DownloadersWidget::_updateFields()
{
    const int row = _list ? _list->currentRow() : -1;
    const bool ok = row >= 0 && row < _programs.size();
    const bool nzbget = ok && _programs.at(row).type == Downloader::NZBGET;
    // only the rows of the program shown (a hidden row of a form keeps its space): API key, or username and password
    int keyRow = -1, userRow = -1;
    QFormLayout::ItemRole role;
    _form->getWidgetPosition(_keyEdit, &keyRow, &role);
    _form->getWidgetPosition(_userEdit, &userRow, &role);
    if (nzbget && keyRow >= 0)
    {
        _form->takeRow(keyRow);
        _keyLbl->hide();
        _keyEdit->hide();
        _form->insertRow(keyRow, _passLbl, _passEdit);
        _form->insertRow(keyRow, _userLbl, _userEdit);
    }
    else if (!nzbget && userRow >= 0)
    {
        _form->takeRow(userRow + 1);
        _form->takeRow(userRow);
        for (QWidget *w : std::initializer_list<QWidget *>{_userLbl, _userEdit, _passLbl, _passEdit})
            w->hide();
        _form->insertRow(userRow, _keyLbl, _keyEdit);
    }
    for (QWidget *w : std::initializer_list<QWidget *>{_keyLbl, _keyEdit})
        w->setVisible(!nzbget);
    for (QWidget *w : std::initializer_list<QWidget *>{_userLbl, _userEdit, _passLbl, _passEdit})
        w->setVisible(nzbget);
    _urlEdit->setPlaceholderText(Downloader::defaultUrl(nzbget ? Downloader::NZBGET : Downloader::SABNZBD));
    _where->setText(nzbget ? tr("The address is the one you open in the browser. The username and the password are in Settings > Security of NZBGet "
                                "(ControlUsername and ControlPassword). The category must exist in Settings > Categories.")
                           : tr("The address is the one you open in the browser. The API key is in Config > General > Security of SABnzbd "
                                "(the NZB key is enough). The category must exist in Config > Categories."));
    const bool http = ok && _programs.at(row).isRemotePlainHttp();
    _warning->setVisible(http);
    if (http)
    {
        _warning->setStyleSheet(QString("color: %1;").arg(_ngPost->isDarkTheme() ? "#fce100" : "#9d5d00"));
        _warning->setText(nzbget ? tr("The address starts with http:// and is not on your local network: the password travels in clear text. Use https:// if you can.")
                                 : tr("The address starts with http:// and is not on your local network: the API key travels in clear text. Use https:// if you can."));
    }
}

void DownloadersWidget::_setTestText(const QString &text, int role)
{
    const bool dark = _ngPost->isDarkTheme();
    if (role == 1)
        _testLbl->setStyleSheet(QString("color: %1;").arg(dark ? "#6ccb5f" : "#107c10"));
    else if (role == 2)
        _testLbl->setStyleSheet(QString("color: %1;").arg(dark ? "#ff99a4" : "#c42b1c"));
    else
        _testLbl->setStyleSheet(QString());
    _testLbl->setText(text);
}
