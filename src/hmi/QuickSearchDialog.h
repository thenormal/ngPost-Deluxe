//========================================================================
//
// ngPost Deluxe: https://github.com/thenormal/ngPost-Deluxe
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, version 3.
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


#ifndef QUICKSEARCHDIALOG_H
#define QUICKSEARCHDIALOG_H

#include <QDialog>
#include <QList>
#include <functional>

class QLineEdit;
class QListWidget;
class QLabel;

/*!
 * \brief Quick search (Ctrl+K): one box to jump to a page, a post, an item of the history or an action.
 *
 * The window is a popup at the top of the main window: type a few words, arrows to choose, Enter to go, Esc to close.
 */
class QuickSearchDialog : public QDialog
{
    Q_OBJECT

public:
    struct Item {
        QString title;
        QString subtitle;
        QString group;                  //!< Page, Action, Post, History
        std::function<void()> run;
    };

    explicit QuickSearchDialog(QWidget *parent, bool animated);

    void setItems(const QList<Item> &items) { _items = items; _filter(); }
    //! "show all the matches in the History": what to do with the words typed (the History page with the same search)
    void setHistorySearch(const std::function<void(const QString &)> &f) { _historySearch = f; }
    void popup();                       //!< centered at the top of the parent, with the focus in the box

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    void _filter();
    void _runCurrent();

    QLineEdit   *_edit;
    QListWidget *_list;
    QLabel      *_empty;
    QLabel      *_more;                 //!< "50 of 87 shown"
    std::function<void(const QString &)> _historySearch;
    enum { sMaxShown = 50 };    //!< lines shown when words are typed (the list scrolls)
    enum { sShowInHistory = -1 }; //!< the last line: all the matching entries in the History
    QList<Item>  _items;
    QList<int>   _shown;                //!< indexes of the items in the list
    bool         _animated;
};

#endif // QUICKSEARCHDIALOG_H
