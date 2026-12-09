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

#ifndef NZBTOOLSWIDGET_H
#define NZBTOOLSWIDGET_H

#include <QWidget>
#include <QList>
#include "utils/NzbEditor.h"
#include "utils/SfvFile.h"
#include <atomic>

class QLabel;
class QListWidget;
class QPushButton;
class QTabWidget;
class QTableWidget;
class QLineEdit;
class QSpinBox;
class QCheckBox;
class QComboBox;
class QProgressBar;
class QThread;

/*!
 * \brief The page "NZB tools": see the content of NZB files, change the title and the password, merge, split, find the
 * duplicate files. The original files are never changed: every result is a new NZB file next to the original.
 * NZB files can be dropped on the page.
 */
class NzbToolsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit NzbToolsWidget(QWidget *parent = nullptr);

    ~NzbToolsWidget() override;

    void addFiles(const QStringList &paths);   //!< NZB files; an .sfv file goes to the tab Verify
    void retranslate();

protected:
    void dragEnterEvent(QDragEnterEvent *e) override;
    void dropEvent(QDropEvent *e) override;

private:
    struct Loaded { QString path; NzbEditor::Nzb nzb; };

    int  _current() const;
    const Loaded *_currentNzb() const;
    void _onChoose();
    void _onRemove();
    void _onSelectionChanged();
    void _showContent();
    void _updateSplitInfo();
    void _onSaveMeta();
    void _onMerge();
    void _onSplit();
    void _onFindDuplicates();
    void _onSaveWithoutDuplicates();
    void _saved(const QStringList &paths);
    void _failed(const QString &error);
    void _updateButtons();
    void _setSfv(const QString &path);
    void _chooseSfv();
    void _chooseVerifyFolder();
    void _startVerify();
    void _stopVerify();
    void _verifyResult(const SfvFile::Result &r);
    void _verifyDone(bool cancelled);
    qint64 _splitBytes() const;
    static QString _size(qint64 bytes);

    QList<Loaded>  _loaded;
    QList<QList<int>> _dupGroups;   //!< result of the last search of duplicates (of the current NZB)

    QLabel       *_title, *_subtitle, *_listLbl, *_summary, *_status;
    QListWidget  *_list;
    QPushButton  *_chooseButton, *_removeButton, *_openFolderButton;
    QTabWidget   *_tabs;
    // content
    QTableWidget *_filesTable;
    // title and password
    QLabel       *_metaHint, *_titleLbl, *_passLbl;
    QLineEdit    *_titleEdit, *_passEdit;
    QPushButton  *_metaButton;
    // merge
    QLabel       *_mergeHint;
    QCheckBox    *_mergeNoDupCB;
    QPushButton  *_mergeButton;
    // split
    QLabel       *_splitHint, *_splitInfo;
    QCheckBox    *_splitFilesCB, *_splitSizeCB;
    QSpinBox     *_splitFilesSpin, *_splitSizeSpin;
    QComboBox    *_splitUnitCB;
    QPushButton  *_splitButton;
    // duplicates
    QLabel       *_dupHint, *_dupInfo;
    QCheckBox    *_dupSizeCB;
    QPushButton  *_dupFindButton, *_dupSaveButton;
    QTableWidget *_dupTable;
    // verify (SFV)
    QLabel       *_verHint, *_verSfvLbl, *_verFolderLbl, *_verSummary;
    QLineEdit    *_verSfvEdit, *_verFolderEdit;
    QPushButton  *_verSfvButton, *_verFolderButton, *_verStartButton, *_verStopButton;
    QProgressBar *_verProgress;
    QTableWidget *_verTable;
    QThread      *_verThread = nullptr;
    std::atomic_bool _verCancel{false};
    QList<SfvFile::Entry> _verEntries;
    int           _verOk = 0, _verMissing = 0, _verWrong = 0;
    QString       _lastFolder;
};

#endif // NZBTOOLSWIDGET_H
