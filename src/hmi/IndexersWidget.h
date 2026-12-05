#ifndef INDEXERSWIDGET_H
#define INDEXERSWIDGET_H

#include <QWidget>
#include "utils/Newznab.h"

class NgPost;
class QAction;
class QFormLayout;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;

/*!
 * \brief Card of the page Servers with the indexers of the page Search:
 * list on the left (on/off box), name, address and API key of the selected one on the right, and "Test connection".
 * The widget works on its own copy of the indexers (cf indexers() / setIndexers()).
 */
class IndexersWidget : public QWidget
{
    Q_OBJECT

public:
    explicit IndexersWidget(NgPost *ngPost, QWidget *parent = nullptr);

    void setIndexers(const QList<Newznab::Indexer> &indexers);
    QList<Newznab::Indexer> indexers() const { return _indexers; }
    void retranslate();
    void addNew();                  //!< "Add an indexer" of the page Search

signals:
    void changed();

private:
    void _fillList();
    void _loadForm(int row);
    void _formEdited();
    void _updateWarning();

    NgPost                  *_ngPost;
    NewznabClient           *_client;
    QList<Newznab::Indexer>  _indexers;
    bool                     _loading = false;
    int                      _testedRow = -1;

    QLabel      *_title, *_hint, *_nameLbl, *_urlLbl, *_keyLbl, *_warning, *_testLbl, *_emptyLbl;
    QListWidget *_list;
    QPushButton *_addButton, *_delButton, *_testButton;
    QWidget     *_formBox;
    QLineEdit   *_nameEdit, *_urlEdit, *_keyEdit;
    QAction     *_showKeyAction;
};

#endif // INDEXERSWIDGET_H
