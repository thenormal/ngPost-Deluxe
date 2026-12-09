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

#include "NfoCard.h"
#include "NgPost.h"
#include "NfoPreviewDialog.h"
#include "utils/NfoWriter.h"
#include "utils/MediaInfoReader.h"
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

// the texts keep the context "MainWindow": they were written there (Settings) and are already translated
static QString mw(const char *text) { return QCoreApplication::translate("MainWindow", text); }

bool NfoCard::sOpen = false;

NfoCard::NfoCard(NgPost *ngPost, QWidget *parent) :
    QFrame(parent), _ngPost(ngPost)
{
    setObjectName("card");
    setAttribute(Qt::WA_StyledBackground, true);
    QVBoxLayout *v = new QVBoxLayout(this);
    v->setContentsMargins(16, 12, 16, 14);
    v->setSpacing(10);
    // one line (what is chosen) that opens the options: the pages Quick Post and Auto Posting
    // have to fit in a small window without scrolling
    _toggle = new QPushButton(this);
    _toggle->setObjectName("linkButton");
    _toggle->setCursor(Qt::PointingHandCursor);
    v->addWidget(_toggle, 0, Qt::AlignLeft);

    _body = new QWidget(this);
    QGridLayout *g = new QGridLayout(_body);
    g->setContentsMargins(0, 0, 0, 0);
    g->setHorizontalSpacing(10);
    g->setVerticalSpacing(8);
    v->addWidget(_body);

    _nfoCB     = new QCheckBox(this);
    _inPostCB  = new QCheckBox(this);
    _passCB    = new QCheckBox(this);
    _mediaCB   = new QCheckBox(this);
    _bannerCB  = new QCheckBox(this);
    _creditCB  = new QCheckBox(this);
    _mediaPath = new QLineEdit(this);
    _mediaButton = new QPushButton(" ... ", this);
    _styleLbl  = new QLabel(this);
    _style     = new QComboBox(this);
    for (const QString &key : NfoWriter::styleKeys())
        _style->addItem(NfoWriter::styleName(NfoWriter::styleFromKey(key)), key);
    _previewBtn = new QPushButton(this);
    _textLbl   = new QLabel(this);
    _text      = new QPlainTextEdit(this);
    _text->setMaximumHeight(48);

    // compact: the card is shown in Quick Post and Auto Posting, under the other options
    g->addWidget(_nfoCB, 0, 0, 1, 3);
    g->addWidget(_inPostCB, 1, 0);
    g->addWidget(_passCB, 1, 1);
    g->addWidget(_mediaCB, 1, 2);
    QHBoxLayout *pathRow = new QHBoxLayout();
    pathRow->addWidget(_mediaPath, 1);
    pathRow->addWidget(_mediaButton);
    g->addLayout(pathRow, 2, 0, 1, 3);
    g->addWidget(_styleLbl, 3, 0);
    QHBoxLayout *styleRow = new QHBoxLayout();
    styleRow->addWidget(_style);
    styleRow->addWidget(_previewBtn);
    styleRow->addStretch(1);
    g->addLayout(styleRow, 3, 1, 1, 2);
    g->addWidget(_bannerCB, 4, 0, 1, 2);
    g->addWidget(_creditCB, 4, 2);
    g->addWidget(_textLbl, 5, 0, Qt::AlignTop);
    g->addWidget(_text, 5, 1, 1, 2);
    g->setColumnStretch(1, 1);
    g->setColumnStretch(2, 1);

    connect(_toggle, &QAbstractButton::clicked, this, [this](){ _setOpen(!sOpen); });
    connect(_nfoCB,    &QAbstractButton::toggled, this, [this](bool on){ _ngPost->_genNfo = on; _updateEnabled(); emit _ngPost->nfoOptionsChanged(); });
    connect(_inPostCB, &QAbstractButton::toggled, this, [this](bool on){ _ngPost->_nfoInPost = on; emit _ngPost->nfoOptionsChanged(); });
    connect(_passCB,   &QAbstractButton::toggled, this, [this](bool on){ _ngPost->_nfoPassword = on; emit _ngPost->nfoOptionsChanged(); });
    connect(_mediaCB,  &QAbstractButton::toggled, this, [this](bool on){ _ngPost->_nfoMedia = on; _updateEnabled(); emit _ngPost->nfoOptionsChanged(); });
    connect(_bannerCB, &QAbstractButton::toggled, this, [this](bool on){ _ngPost->_nfoBanner = on; emit _ngPost->nfoOptionsChanged(); });
    connect(_creditCB, &QAbstractButton::toggled, this, [this](bool on){ _ngPost->_nfoCredit = on; emit _ngPost->nfoOptionsChanged(); });
    connect(_style, QOverload<int>::of(&QComboBox::activated), this, [this](int i){
        _ngPost->_nfoStyle = _style->itemData(i).toString();
        emit _ngPost->nfoOptionsChanged();
    });
    connect(_previewBtn, &QAbstractButton::clicked, this, [this](){
        if (NfoPreviewDialog::run(this, _ngPost->appName(), NgPost::versionLabel(), _ngPost->_nfoStyle, _ngPost->_nfoAscii, _ngPost->_nfoBanner, _ngPost->_nfoCredit))
            emit _ngPost->nfoOptionsChanged();
    });
    connect(_mediaPath, &QLineEdit::editingFinished, this, [this](){
        _ngPost->_mediaInfoPath = QDir::fromNativeSeparators(_mediaPath->text().trimmed());
        _updateMediaStatus();
        emit _ngPost->nfoOptionsChanged();
    });
    connect(_mediaButton, &QAbstractButton::clicked, this, [this](){
        QString file = QFileDialog::getOpenFileName(this, mw("Choose the MediaInfo program"), _mediaPath->text());
        if (!file.isEmpty())
        {
            _mediaPath->setText(QDir::toNativeSeparators(file));
            _ngPost->_mediaInfoPath = file;
            _updateMediaStatus();
            emit _ngPost->nfoOptionsChanged();
        }
    });
    connect(_text, &QPlainTextEdit::textChanged, this, [this](){
        if (_ngPost->_nfoText != _text->toPlainText())
        {
            _ngPost->_nfoText = _text->toPlainText();
            emit _ngPost->nfoOptionsChanged();
        }
    });
    connect(_ngPost, &NgPost::nfoOptionsChanged, this, &NfoCard::refresh);

    refresh();
    retranslate();
}

void NfoCard::refresh()
{
    // the options may have been changed by another card: no signal while the controls are updated
    QSignalBlocker b1(_nfoCB), b2(_inPostCB), b3(_passCB), b4(_mediaCB), b5(_text), b6(_mediaPath), b7(_style), b8(_bannerCB), b9(_creditCB);
    _style->setCurrentIndex(qMax(0, NfoWriter::styleKeys().indexOf(_ngPost->_nfoStyle)));
    _nfoCB->setChecked(_ngPost->_genNfo);
    _inPostCB->setChecked(_ngPost->_nfoInPost);
    _passCB->setChecked(_ngPost->_nfoPassword);
    _mediaCB->setChecked(_ngPost->_nfoMedia);
    _bannerCB->setChecked(_ngPost->_nfoBanner);
    _creditCB->setChecked(_ngPost->_nfoCredit);
    if (_mediaPath->text() != QDir::toNativeSeparators(_ngPost->_mediaInfoPath))
        _mediaPath->setText(QDir::toNativeSeparators(_ngPost->_mediaInfoPath));
    if (_text->toPlainText() != _ngPost->_nfoText)
        _text->setPlainText(_ngPost->_nfoText);
    _updateEnabled();
    _updateMediaStatus();
    _updateSummary();
}

void NfoCard::_setOpen(bool open)
{
    sOpen = open;
    emit _ngPost->nfoOptionsChanged(); // all the cards (Quick Post, Auto Posting) follow
}

void NfoCard::_updateSummary()
{
    QString state = _ngPost->_genNfo
        ? QCoreApplication::translate("NfoCard", "on, style %1").arg(NfoWriter::styleName(NfoWriter::styleFromKey(_ngPost->_nfoStyle)))
        : QCoreApplication::translate("NfoCard", "off");
    _toggle->setText(QString(sOpen ? "▾ " : "▸ ") + mw("NFO file") + (sOpen ? QString() : QString(": %1").arg(state)));
}

void NfoCard::_updateEnabled()
{
    // the details are only shown when the NFO is on: the card stays small (it is under the other options)
    _body->setVisible(sOpen);
    bool on = _ngPost->_genNfo;
    for (QWidget *w : {static_cast<QWidget*>(_inPostCB), static_cast<QWidget*>(_passCB), static_cast<QWidget*>(_mediaCB),
                       static_cast<QWidget*>(_mediaPath), static_cast<QWidget*>(_mediaButton),
                       static_cast<QWidget*>(_styleLbl), static_cast<QWidget*>(_style), static_cast<QWidget*>(_previewBtn),
                       static_cast<QWidget*>(_bannerCB), static_cast<QWidget*>(_creditCB),
                       static_cast<QWidget*>(_textLbl), static_cast<QWidget*>(_text)})
        w->setVisible(on);
    _inPostCB->setEnabled(on);
    _passCB->setEnabled(on);
    _mediaCB->setEnabled(on);
    _bannerCB->setEnabled(on);
    _creditCB->setEnabled(on);
    _text->setEnabled(on);
    _textLbl->setEnabled(on);
    bool media = on && _ngPost->_nfoMedia;
    _mediaPath->setEnabled(media);
    _mediaButton->setEnabled(media);
}

void NfoCard::_updateMediaStatus()
{
    // the field shows what is used (when no path is chosen) and is red when MediaInfo can't be found
    QString program = MediaInfoReader::findProgram(_ngPost->_mediaInfoPath);
    QString status = program.isEmpty()
        ? mw("MediaInfo was not found: the NFO file will have no media information.")
        : mw("MediaInfo found: %1").arg(QDir::toNativeSeparators(program));
    _mediaPath->setToolTip(status);
    _mediaPath->setPlaceholderText(program.isEmpty() ? status
                                                     : mw("Path of MediaInfo (empty = automatic)") + " - " + status);
    _mediaPath->setStyleSheet(program.isEmpty() && _ngPost->_nfoMedia ? "QLineEdit { color: #c0392b; }" : QString());
}

void NfoCard::retranslate()
{
    _nfoCB->setText(mw("Write an NFO file next to the nzb (name, date, files, archive, par2)"));
    _inPostCB->setText(mw("Also post the NFO file with the files"));
    _passCB->setText(mw("Write the password of the archive in the NFO file"));
    _mediaCB->setText(mw("Include media information (MediaInfo)"));
    _mediaCB->setToolTip(mw("Include media information (MediaInfo): duration, video, audio and subtitles"));
    _mediaButton->setToolTip(mw("Choose the MediaInfo program"));
    _bannerCB->setText(QCoreApplication::translate("NfoCard", "Show the banner with the name of the program"));
    _bannerCB->setToolTip(QCoreApplication::translate("NfoCard", "The big title at the top of the NFO. Off: only the title of the post is shown."));
    _creditCB->setText(QCoreApplication::translate("NfoCard", "Show the name of the program"));
    _creditCB->setToolTip(QCoreApplication::translate("NfoCard", "The line at the end of the NFO and the line \"Posted with\". Off: the NFO doesn't mention the program."));
    _styleLbl->setText(QCoreApplication::translate("NfoCard", "Style:"));
    _previewBtn->setText(QCoreApplication::translate("NfoCard", "Preview..."));
    _previewBtn->setToolTip(QCoreApplication::translate("NfoCard", "See an example of each style and choose it (also the option for only ASCII characters)."));
    _style->setToolTip(QCoreApplication::translate("NfoCard", "The look of the NFO file"));
    _textLbl->setText(mw("Text added at the end of the NFO file:"));
    _passCB->setToolTip(mw("Careful: a password in a posted NFO is readable by everyone who downloads the post."));
    _toggle->setToolTip(mw("When the names of the files are hidden (obfuscation) the NFO that is posted lists no file name."));
    _updateMediaStatus();
    _updateSummary();
}
