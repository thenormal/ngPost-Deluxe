#include "AfterPostWidget.h"
#include "NgPost.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

AfterPostWidget::AfterPostWidget(NgPost *ngPost, QWidget *parent) :
    QWidget(parent), _ngPost(ngPost)
{
    QGridLayout *g = new QGridLayout(this);
    g->setContentsMargins(0, 0, 0, 0);
    g->setHorizontalSpacing(10);
    g->setVerticalSpacing(8);

    _intro = new QLabel(this);
    _intro->setObjectName("hint");
    _intro->setWordWrap(true);

    _copyCB = new QCheckBox(this);
    _copyCB->setObjectName("nzbCopyCB");
    _folderEdit = new QLineEdit(this);
    _folderEdit->setObjectName("nzbCopyFolderEdit");
    _folderButton = new QPushButton(" ... ", this);

    _uploadCB = new QCheckBox(this);
    _uploadCB->setObjectName("nzbUploadCB");
    _urlEdit = new QLineEdit(this);
    _urlEdit->setObjectName("nzbUploadUrlEdit");
    _urlEdit->setPlaceholderText("https://...  ftp://user:pass@host/folder");
    _urlError = new QLabel(this);
    _urlError->setObjectName("errorLabel");
    _urlError->setStyleSheet("color: #d13438;");
    _urlError->setWordWrap(true);
    _urlError->hide();

    _sendCB = new QCheckBox(this);
    _sendCB->setObjectName("nzbSendCB");
    _programCB = new QComboBox(this);
    _programCB->setObjectName("nzbSendToCB");
    _programCB->setMinimumWidth(180);
    _catLbl = new QLabel(this);
    _catEdit = new QLineEdit(this);
    _catEdit->setObjectName("nzbSendCategoryEdit");
    _catEdit->setMaximumWidth(180);

    _hint = new QLabel(this);
    _hint->setObjectName("hint");
    _hint->setWordWrap(true);

    QHBoxLayout *folder = new QHBoxLayout();
    folder->addWidget(_folderEdit, 1);
    folder->addWidget(_folderButton);
    QHBoxLayout *send = new QHBoxLayout();
    send->addWidget(_programCB);
    send->addSpacing(12);
    send->addWidget(_catLbl);
    send->addWidget(_catEdit);
    send->addStretch(1);

    g->addWidget(_intro, 0, 0, 1, 2);
    g->addWidget(_copyCB, 1, 0);
    g->addLayout(folder, 1, 1);
    g->addWidget(_uploadCB, 2, 0);
    g->addWidget(_urlEdit, 2, 1);
    g->addWidget(_urlError, 3, 1);
    g->addWidget(_sendCB, 4, 0);
    g->addLayout(send, 4, 1);
    g->addWidget(_hint, 5, 0, 1, 2);
    g->setColumnStretch(1, 1);

    connect(_copyCB, &QAbstractButton::toggled, this, [this](bool on) {
        if (_loading)
            return;
        _ngPost->_nzbCopy = on;
        if (on && _folderEdit->text().trimmed().isEmpty())
            _folderButton->click();
        _update();
        emit changed();
    });
    connect(_folderEdit, &QLineEdit::editingFinished, this, [this]() {
        const QString folder = QDir::fromNativeSeparators(_folderEdit->text().trimmed());
        if (folder == _ngPost->_nzbCopyFolder)
            return;
        _ngPost->_nzbCopyFolder = folder;
        emit changed();
    });
    connect(_folderButton, &QPushButton::clicked, this, [this]() {
        const QString start = _folderEdit->text().trimmed().isEmpty() ? _ngPost->_nzbPath : _folderEdit->text().trimmed();
        const QString folder = QFileDialog::getExistingDirectory(this, tr("Folder where the NZB files are copied"), start);
        if (folder.isEmpty())
        {
            if (_folderEdit->text().trimmed().isEmpty())
                _copyCB->setChecked(false);
            return;
        }
        _folderEdit->setText(QDir::toNativeSeparators(folder));
        _ngPost->_nzbCopyFolder = folder;
        emit changed();
    });
    connect(_uploadCB, &QAbstractButton::toggled, this, [this](bool on) {
        if (_loading)
            return;
        _ngPost->_nzbUpload = on;
        _update();
        if (on && _urlEdit->text().trimmed().isEmpty())
            _urlEdit->setFocus();
        emit changed();
    });
    connect(_urlEdit, &QLineEdit::editingFinished, this, &AfterPostWidget::_urlEdited);
    connect(_sendCB, &QAbstractButton::toggled, this, [this](bool on) {
        if (_loading)
            return;
        _ngPost->_nzbSend = on;
        if (on && _ngPost->_nzbSendTo.isEmpty() && _programCB->currentIndex() >= 0)
            _ngPost->_nzbSendTo = _programCB->currentData().toString();
        _update();
        emit changed();
    });
    connect(_programCB, static_cast<void(QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, [this](int) {
        if (_loading || _programCB->currentData().toString().isEmpty())
            return;
        _ngPost->_nzbSendTo = _programCB->currentData().toString();
        emit changed();
    });
    connect(_catEdit, &QLineEdit::editingFinished, this, [this]() {
        if (_catEdit->text().trimmed() == _ngPost->_nzbSendCategory)
            return;
        _ngPost->_nzbSendCategory = _catEdit->text().trimmed();
        emit changed();
    });
    retranslate();
}

void AfterPostWidget::load(NgPost *ngPost)
{
    _ngPost  = ngPost;
    _loaded  = true;
    _loading = true;
    _copyCB->setChecked(_ngPost->_nzbCopy);
    _folderEdit->setText(QDir::toNativeSeparators(_ngPost->_nzbCopyFolder));
    _uploadCB->setChecked(_ngPost->_nzbUpload && !_ngPost->_urlNzbUploadStr.isEmpty());
    _urlEdit->setText(_ngPost->_urlNzbUploadStr);
    _sendCB->setChecked(_ngPost->_nzbSend);
    _catEdit->setText(_ngPost->_nzbSendCategory);
    _loading = false;
    reloadPrograms();
}

void AfterPostWidget::reloadPrograms()
{
    if (!_loaded)
        return;
    _loading = true;
    _programCB->clear();
    int sel = -1;
    for (const Downloader::Program &p : _ngPost->_downloaders)
    {
        if (!p.isValid())
            continue;
        _programCB->addItem(QString("%1 (%2)").arg(p.displayName(), Downloader::typeName(p.type)), p.displayName());
        if (p.displayName() == _ngPost->_nzbSendTo || p.name == _ngPost->_nzbSendTo)
            sel = _programCB->count() - 1;
    }
    if (_programCB->count() == 0)
        _programCB->addItem(tr("No download program: add one in Servers"), QString());
    else if (sel < 0 && !_ngPost->_nzbSendTo.isEmpty())
    {   // the program chosen is not there anymore: say it instead of sending elsewhere
        _programCB->insertItem(0, tr("%1 (not found)").arg(_ngPost->_nzbSendTo), QString());
        sel = 0;
    }
    _programCB->setCurrentIndex(qMax(sel, 0));
    _loading = false;
    _update();
}

void AfterPostWidget::_update()
{
    const bool hasProgram = !_programCB->currentData().toString().isEmpty() || _programCB->count() > 1;
    _folderEdit->setEnabled(_copyCB->isChecked());
    _folderButton->setEnabled(_copyCB->isChecked());
    _urlEdit->setEnabled(_uploadCB->isChecked());
    _sendCB->setEnabled(hasProgram || _sendCB->isChecked());
    _programCB->setEnabled(_sendCB->isChecked() && hasProgram);
    _catEdit->setEnabled(_sendCB->isChecked() && hasProgram);
    _catLbl->setEnabled(_catEdit->isEnabled());
}

void AfterPostWidget::_urlEdited()
{
    QString error;
    if (_urlEdit->text().trimmed() == _ngPost->_urlNzbUploadStr)
    {
        _urlError->hide();
        return;
    }
    if (!_ngPost->setNzbUploadUrl(_urlEdit->text(), &error))
    {
        _urlError->setText(error);
        _urlError->show();
        return;
    }
    _urlError->hide();
    emit changed();
}

void AfterPostWidget::retranslate()
{
    _intro->setText(tr("Once a post is complete (after its verification, if it is on), its NZB file can also go to these places. "
                       "The NZB file always stays in the folder of the NZB files."));
    _copyCB->setText(tr("Copy it in the folder"));
    _folderButton->setToolTip(tr("Choose the folder"));
    _folderEdit->setPlaceholderText(tr("For example the watched folder of SABnzbd or NZBGet"));
    _uploadCB->setText(tr("Send it to the address"));
    _urlEdit->setToolTip(tr("HTTP or HTTPS: the file is sent in a form, field \"file\". FTP: it is put in the folder of the address."));
    _sendCB->setText(tr("Send it to"));
    _catLbl->setText(tr("Category"));
    _catEdit->setPlaceholderText(tr("the one of the program"));
    _hint->setText(tr("The NZB of a post with missing Articles is not sent (it is sent once they are posted again). "
                      "A sending that fails is tried again after 30 s, 2 min and 10 min, then you get a notification (\"post has errors\")."));
    reloadPrograms();
}

QString AfterPostWidget::describe(NgPost *ngPost)
{
    const AfterPost::Settings s = ngPost->afterPostSettings();
    QStringList where;
    if (s.copy && !s.folder.isEmpty())
        where << tr("the folder %1").arg(QDir::toNativeSeparators(s.folder));
    if (s.upload)
        where << AfterPost::safeUrl(s.url);
    if (s.send)
        where << s.program.displayName();
    if (where.isEmpty())
        return QString();
    return tr("Once complete, the NZB is also sent to: %1.").arg(where.join(", "));
}
