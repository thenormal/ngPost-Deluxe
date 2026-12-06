#ifndef DOWNLOADERSWIDGET_H
#define DOWNLOADERSWIDGET_H

#include <QWidget>
#include "utils/Downloader.h"

class NgPost;
class QAction;
class QComboBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

/*!
 * \brief Card of the page Servers with the download programs (SABnzbd, NZBGet) that receive the NZB files of the page Search:
 * list on the left (on/off box), type, name, address, API key or username and password, category, and "Test connection".
 * The widget works on its own copy of the programs (cf programs() / setPrograms()).
 */
class DownloadersWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DownloadersWidget(NgPost *ngPost, QWidget *parent = nullptr);

    void setPrograms(const QList<Downloader::Program> &programs);
    QList<Downloader::Program> programs() const { return _programs; }
    void retranslate();
    void addNew();                  //!< "Add a download program" of the page Search

signals:
    void changed();

private:
    void _fillList();
    void _loadForm(int row);
    void _formEdited();
    void _typeChanged();
    void _updateFields();           //!< API key for SABnzbd, username and password for NZBGet, http warning
    void _setTestText(const QString &text, int role); //!< role: 0 normal, 1 ok, 2 error

    NgPost                    *_ngPost;
    DownloaderClient          *_client;
    QList<Downloader::Program> _programs;
    bool                       _loading = false;
    int                        _testedRow = -1;

    QLabel      *_title, *_hint, *_typeLbl, *_nameLbl, *_urlLbl, *_keyLbl, *_userLbl, *_passLbl, *_catLbl;
    QLabel      *_warning, *_testLbl, *_emptyLbl, *_where;
    QListWidget *_list;
    QPushButton *_addButton, *_delButton, *_testButton;
    QWidget     *_formBox;
    QFormLayout *_form;
    QComboBox   *_typeCB;
    QLineEdit   *_nameEdit, *_urlEdit, *_keyEdit, *_userEdit, *_passEdit, *_catEdit;
    QAction     *_showKeyAction, *_showPassAction;
};

#endif // DOWNLOADERSWIDGET_H
